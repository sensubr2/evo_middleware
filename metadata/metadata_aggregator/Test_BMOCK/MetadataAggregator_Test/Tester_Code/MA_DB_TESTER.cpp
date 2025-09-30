// MA_DB_TESTER.cpp : Defines the entry point for the console application.
//

#define BOOST_TEST_MODULE MyTest
#include "stdafx.h"
#include "stdbool.h"
#include "stdint.h"
#include "ma_db_api.h"
#include "ma_db_write_api.h"
#include "data_util_api.h"

//#include "detail\bmock_expect.hpp"
#include <bmock/pp_assert.hpp>

#ifndef MAX_ULONG_VALUE
#define MAX_ULONG_VALUE (0xFFFFFFFFUL)
#endif

extern "C" void OSInit();
extern "C" void OSTerm();
extern "C" void Ma_Db_Write_Req_Handler(uint32_t event, void *payload);
extern "C" MA_DB_STATUS Ma_Db_Util_Create_Def_SysString(uint8_t *str, uint32_t str_len,
                                             SYSTEMSTRING_Handle *handle);


#include "ma_db_task.h"
using namespace std;
using namespace bmock;

bool use_max_string = false;

struct madb_tester
{
    madb_tester()
    {
        OSInit();
        memset(test_case_name, 0 ,sizeof(test_case_name));
    }

    ~madb_tester()
    {
        printf("\n Exiting testcase %s \n",test_case_name);
    }

    void set_testcasename(char *testcasename)
    {
        strncpy(test_case_name, testcasename, sizeof(test_case_name));
        printf("\n test case name = %s\n", test_case_name);
    }
    char test_case_name[100];
};

void SetUseMaxStringFlag(bool flag)
{
	use_max_string = flag;
}

bool IsMaxStringFlagSet()
{
	return use_max_string;
}

DATA_UTIL_STATUS Get_Object_Type(struct data_util_response * self,
                                DATA_UTIL_ULONG index,
                                DATA_UTIL_OBJECT_TYPE *object_type)
{
    MOCK(3, (IN_PTR(self), IN(index), OUT(object_type)));
	*object_type = DATA_UTIL_OBJECT_TYPE_VIDEO;
    return DATA_UTIL_STATUS_OK;
}

DATA_UTIL_STATUS Start_Object_Retreival(struct data_util_response * self,
                                        DATA_UTIL_ULONG index_to_retrieve)
{
    MOCK(2, (IN_PTR(self), IN(index_to_retrieve)));
    return DATA_UTIL_STATUS_OK;
}

DATA_UTIL_STATUS Finish_Object_Retreival(struct data_util_response * self,
                                                    DATA_UTIL_ULONG index_to_retrieve)
{
    MOCK(2, (IN_PTR(self), IN(index_to_retrieve)));
    return DATA_UTIL_STATUS_OK;
}

DATA_UTIL_STATUS Get_Property_Num_Instance(struct data_util_response * self,
                                                  DATA_UTIL_ULONG index_to_retrieve,
                                                  DATA_PROPERTY_ID property_id,
                                                  DATA_UTIL_ULONG * number_of_instance)
{
    MOCK(4, (IN_PTR(self), IN(index_to_retrieve), IN(property_id), OUT(number_of_instance)));
	*number_of_instance = 1;
    return DATA_UTIL_STATUS_OK;
}

DATA_UTIL_ULONG g_int = 0;

DATA_UTIL_STATUS Get_Property_Byte(struct data_util_response * self,
                                    DATA_UTIL_ULONG index_to_retrieve,
                                    DATA_UTIL_ULONG instance_to_retrieve,
                                    DATA_PROPERTY_ID property_id,
                                    DATA_UTIL_UBYTE * byte_data)
{
    MOCK(5, (IN_PTR(self), IN(index_to_retrieve), IN(instance_to_retrieve), IN(property_id), OUT(byte_data)));
	*byte_data = g_int++;
    return DATA_UTIL_STATUS_OK;
}

DATA_UTIL_STATUS Get_Property_Short(struct data_util_response * self,
                                                  DATA_UTIL_ULONG index_to_retrieve,
                                                  DATA_UTIL_ULONG instance_to_retrieve,
                                                  DATA_PROPERTY_ID property_id,
                                                  DATA_UTIL_USHORT * short_data)
{
    MOCK(5, (IN_PTR(self), IN(index_to_retrieve), IN(instance_to_retrieve), IN(property_id), OUT(short_data)));
	*short_data = g_int++;
    return DATA_UTIL_STATUS_OK;
}

DATA_UTIL_STATUS Get_Property_Long(struct data_util_response * self,
                                                  DATA_UTIL_ULONG index_to_retrieve,
                                                  DATA_UTIL_ULONG instance_to_retrieve,
                                                  DATA_PROPERTY_ID property_id,
                                                  DATA_UTIL_ULONG * long_data)
{
    MOCK(5, (IN_PTR(self), IN(index_to_retrieve), IN(instance_to_retrieve), IN(property_id), OUT(long_data)));
    *long_data = g_int++;
	return DATA_UTIL_STATUS_OK;
}

DATA_UTIL_STATUS Get_Property_Bool(struct data_util_response * self,
                                                  DATA_UTIL_ULONG index_to_retrieve,
                                                  DATA_UTIL_ULONG instance_to_retrieve,
                                                  DATA_PROPERTY_ID property_id,
                                                  DATA_UTIL_BOOL *bool_data
                                                  )
{
    MOCK(5, (IN_PTR(self), IN(index_to_retrieve), IN(instance_to_retrieve), IN(property_id), OUT(bool_data)));
	*bool_data = DATA_UTIL_TRUE;
    return DATA_UTIL_STATUS_OK;
}

DATA_UTIL_STATUS Data_Retreival_Complete(struct data_util_response * self)
{
    MOCK(1, (IN_PTR(self)));
    return DATA_UTIL_STATUS_OK;
}

DATA_UTIL_STATUS Get_Property_String(struct data_util_response * self,
                                                  DATA_UTIL_ULONG index_to_retrieve,
                                                  DATA_UTIL_ULONG instance_to_retrieve,
                                                  DATA_PROPERTY_ID property_id,
                                                  DATA_STRING_HANDLE *string_data)
{
    static uint32_t count = 0;
    uint8_t str[256] = {0};

    MOCK(5, (IN_PTR(self), IN(index_to_retrieve), IN(instance_to_retrieve), IN(property_id), OUT(string_data)));


	if(IsMaxStringFlagSet())
	{
		_snprintf((char *)str, 256, "%s", (char *)"http-get:*:audio/mpeg:DLNA.ORG_PN=MP3;DLNA.ORG_OP=01;DLNA.ORG_CI=0;DLNA.ORG_CI=0;DLNA.ORG_CI=0;DLNA.ORG_CI=0;DLNA.ORG_CI=0;DLNA.ORG_CI=0;DLNA.ORG_CI=0;DLNA.ORG_CI=0");
	}
	else
	{
		_snprintf((char *)str, 256, "%s", (char *)"default_str");
	}

    if(property_id == DATA_UTIL_PROPERTY_OBJECT_ID)
    {
        sprintf((char *)str,"%s%lu",str,count);
        count++;
    }

    SYSTEMSTRING_Create(&str[0],
                        strlen((const char *)str),
                        SYSTEMSTRING_ENCODING_UTF8,
                        SYSTEMLANG_ISO639_any,
                        true,
                        string_data);

    return DATA_UTIL_STATUS_OK;
}

DATA_UTIL_RESPONSE f_self =
{
    Get_Object_Type,
    Start_Object_Retreival,
    Finish_Object_Retreival,
    Get_Property_Num_Instance,
    Get_Property_Byte,
    Get_Property_Short,
    Get_Property_Long,
    Get_Property_String,
    Get_Property_Bool,
    Data_Retreival_Complete
};

DATA_UTIL_RESPONSE *GetMockDataUtil()
{
	return &f_self;
}

void create_mocks()
{
    //BMOCK_CREATE_MOCK("unsigned short Get_Object_Type(struct data_util_response *,unsigned long,enum data_util_object_type *)");
    //BMOCK_CREATE_MOCK("unsigned short Start_Object_Retreival(struct data_util_response *,unsigned long)");
    //BMOCK_CREATE_MOCK("unsigned short Finish_Object_Retreival(struct data_util_response *,unsigned long)");
    //BMOCK_CREATE_MOCK("unsigned short Get_Property_Num_Instance(struct data_util_response *,unsigned long,enum data_property_id,unsigned long *)");
    //BMOCK_CREATE_MOCK("unsigned short Get_Property_Byte(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,unsigned char *)");
    //BMOCK_CREATE_MOCK("unsigned short Get_Property_Short(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,unsigned short *)");
    //BMOCK_CREATE_MOCK("unsigned short Get_Property_Long(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,unsigned long *)");
    //BMOCK_CREATE_MOCK("unsigned short Get_Property_Bool(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,enum DATA_UTIL_bool *)");
    ////BMOCK_CREATE_MOCK("unsigned short Get_Property_String(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,void **)");
    //BMOCK_CREATE_MOCK("unsigned short Get_Property_String(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,void **)");
    //BMOCK_CREATE_MOCK("unsigned short Data_Retreival_Complete(struct data_util_response *)");
    BMOCK_CREATE_MOCK(*);
}

void CreateMaxWriteExpectations(uint32_t no_of_rows,DATA_UTIL_OBJECT_TYPE object_type)
{
	uint32_t index = 0;
	DATA_UTIL_BOOL bool_data = DATA_UTIL_TRUE;
    DATA_UTIL_ULONG long_data = 0;
    DATA_UTIL_USHORT ushort_data = 0;
    DATA_UTIL_UBYTE byte_data = 0;
    DATA_UTIL_ULONG instance = 0;    
	DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;

	BMOCK_CREATE_MOCK("enum data_util_status Get_Object_Type(struct data_util_response *,unsigned long,enum data_util_object_type *)");
    BMOCK_CREATE_MOCK("enum data_util_status Start_Object_Retreival(struct data_util_response *,unsigned long)");
    BMOCK_CREATE_MOCK("enum data_util_status Finish_Object_Retreival(struct data_util_response *,unsigned long)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Num_Instance(struct data_util_response *,unsigned long,enum data_property_id,unsigned long *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Byte(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,unsigned char *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Short(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,unsigned short *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Long(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,unsigned long *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Bool(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,enum DATA_UTIL_bool *)");
    BMOCK_CREATE_MOCK("enum data_util_status Data_Retreival_Complete(struct data_util_response *)");

    BMOCK_NON_STRICT {
        for(index = 0;index<no_of_rows; index++)
        {
            BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(&f_self,index,&object_type));
            BMOCK_EXPECT_RETURN(ret_status,Start_Object_Retreival(&f_self,index));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Bool(&f_self,index,instance,DATA_UTIL_PROPERTY_VIEWED,&bool_data));
            BMOCK_EXPECT_RETURN(ret_status,Finish_Object_Retreival(&f_self, index));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_DURATION,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_RES_BITRATE,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_RECORD_STATUS,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_CONTENT_STATUS,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_BOOKING_TYPE,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_BOOKING_SOURCE,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_BASE_BOOKING_TYPE,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_SERIES_ID,&long_data));
        }
    }
}

static void create_video_write_expectations()
{
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;
    DATA_UTIL_BOOL bool_data = DATA_UTIL_TRUE;
    DATA_UTIL_ULONG long_data = 0;
    DATA_UTIL_USHORT ushort_data = 0;
    DATA_UTIL_UBYTE byte_data = 0;
    DATA_UTIL_ULONG instance = 0;
    DATA_PROPERTY_ID property_id = DATA_UTIL_PROPERTY_DURATION;
    DATA_STRING_HANDLE string_data;
    DATA_UTIL_ULONG index = 0;
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_VIDEO;
	DATA_STRING_HANDLE empty_string;
    Ma_Db_Util_Create_Def_SysString((uint8_t*)"default_str", strlen("default_str"), &string_data);
	Ma_Db_Util_Create_Def_SysString((uint8_t*)"", strlen(""), &empty_string);

    BMOCK_NON_STRICT {
        BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(&f_self,index, &object_type));
        BMOCK_EXPECT_RETURN(ret_status,Start_Object_Retreival(&f_self,index));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Bool(&f_self,index,instance,DATA_UTIL_PROPERTY_VIEWED,&bool_data));
        BMOCK_EXPECT_RETURN(ret_status,Finish_Object_Retreival(&f_self, index));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_DURATION,&long_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_RES_BITRATE,&long_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_RECORD_STATUS,&long_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_CONTENT_STATUS,&long_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_BOOKING_TYPE,&long_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_BOOKING_SOURCE,&long_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_BASE_BOOKING_TYPE,&long_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_SERIES_ID,&long_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_OBJECT_ID,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_TITLE,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_UDN,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_RATING,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_RES,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_RES_PROTOCOL_INFO,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_EXT_EVENT_DESCR,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_EXT_EVENT_INFO,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_GENRE,&empty_string));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_ALBUM_ART_URI,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_ACTOR,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_DIRECTOR,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_FRIENDLY_NAME,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_LOCATOR_EVENT,&string_data));

        /* Expectations below commented as currently no property is of type byte and short */
        /*BMOCK_EXPECT_RETURN(ret_status,Get_Property_Byte(&f_self,index,instance,property_id,&byte_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Short(&f_self,index,instance,property_id,&ushort_data));*/

        BMOCK_EXPECT_RETURN(ret_status,Data_Retreival_Complete(&f_self));
    }
}

static void Create_Audio_Write_Expectations()
{
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;
    DATA_UTIL_BOOL bool_data = DATA_UTIL_TRUE;
    DATA_UTIL_ULONG long_data = 0;
    DATA_UTIL_USHORT ushort_data = 0;
    DATA_UTIL_UBYTE byte_data = 0;
    DATA_UTIL_ULONG instance = 0;
    DATA_STRING_HANDLE string_data;
    DATA_UTIL_ULONG index = 0;
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_AUDIO;

    Ma_Db_Util_Create_Def_SysString((uint8_t*)"default_str", strlen("default_str"), &string_data);

    BMOCK_NON_STRICT {
        BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(&f_self,index, &object_type));
        BMOCK_EXPECT_RETURN(ret_status,Start_Object_Retreival(&f_self,index));
        BMOCK_EXPECT_RETURN(ret_status,Finish_Object_Retreival(&f_self, index));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_DURATION,&long_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_RES_BITRATE,&long_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_OBJECT_ID,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_TITLE,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_UDN,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_RATING,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_RES,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_RES_PROTOCOL_INFO,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_EXT_EVENT_DESCR,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_EXT_EVENT_INFO,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_GENRE,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_ALBUM_ART_URI,&string_data));

        /* Expectations below commented as currently no property is of type byte and short */
        /*BMOCK_EXPECT_RETURN(ret_status,Get_Property_Byte(&f_self,index,instance,property_id,&byte_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Short(&f_self,index,instance,property_id,&ushort_data));*/

        BMOCK_EXPECT_RETURN(ret_status,Data_Retreival_Complete(&f_self));
    }
}

static void PrintObjectProperties(MA_DB_OBJECT_HANDLE resp_handle)
{

    MA_DB_STATUS status;
    MA_DB_ULONG indx = 0;
    MA_DB_ULONG instance = 0;
    MA_DB_Get_PropertyCount(resp_handle, MA_DB_PROPERTY_OBJ_ID, &instance);
    char data[512] = {0};
    MA_DB_REQUESTED_DATA resp_data = {0};

    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_OBJ_ID, &resp_data);
    printf("\n Object-Id = %s \n",data);
    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_PARENT_ID, &resp_data);
    printf("\n MA_DB_PROPERTY_PARENT_ID = %s \n",data);

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_TITLE, &resp_data);
    printf("\n MA_DB_PROPERTY_TITLE = %s \n",data);

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_CLASS, &resp_data);
    printf("\n MA_DB_PROPERTY_CLASS = %s \n",data);

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_DESCRIPTION, &resp_data);
    printf("\n MA_DB_PROPERTY_DESCRIPTION = %s \n",data);

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_LONG_DESCRIPTION, &resp_data);
    printf("\n MA_DB_PROPERTY_LONG_DESCRIPTION = %s \n",data);

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_RES, &resp_data);
    printf("\n MA_DB_PROPERTY_RES = %s \n",data);

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_UPNP_GENRE, &resp_data);
    printf("\n MA_DB_PROPERTY_UPNP_GENRE = %s \n",data);

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_RIGHTS, &resp_data);
    printf("\n MA_DB_PROPERTY_PRODUCER = %s \n",data);

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_ACTOR, &resp_data);
    printf("\n MA_DB_PROPERTY_ACTOR = %s \n",data);

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_RES_PROTOCOL_INFO, &resp_data);
    printf("\n MA_DB_PROPERTY_RES_PROTOCOL_INFO = %s \n",data);


    memset(&resp_data, 0, sizeof(resp_data));
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_RES_DURATION, &resp_data);
    printf("\n MA_DB_PROPERTY_RES_DURATION = %u \n",resp_data.ulong_value);

    memset(&resp_data, 0, sizeof(resp_data));
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_RES_BITRATE, &resp_data);
    printf("\n MA_DB_PROPERTY_RES_BITRATE = %u \n",resp_data.ulong_value);

    memset(&resp_data, 0, sizeof(resp_data));
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_CHILD_COUNT, &resp_data);
    printf("\n MA_DB_PROPERTY_CHILD_COUNT = %u \n",resp_data.ulong_value);

    memset(&resp_data, 0, sizeof(resp_data));
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_RECORD_STATUS, &resp_data);
    printf("\n MA_DB_PROPERTY_RECORD_STATUS = %u \n",resp_data.ulong_value);


    memset(&resp_data, 0, sizeof(resp_data));
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_CONTENT_STATUS, &resp_data);
    printf("\n MA_DB_PROPERTY_CONTENT_STATUS = %u \n",resp_data.ulong_value);


    memset(&resp_data, 0, sizeof(resp_data));
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_BOOKING_TYPE, &resp_data);
    printf("\n MA_DB_PROPERTY_BOOKING_TYPE = %u \n",resp_data.ulong_value);


    memset(&resp_data, 0, sizeof(resp_data));
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_BASE_TYPE, &resp_data);
    printf("\n MA_DB_PROPERTY_BASE_TYPE = %u \n",resp_data.ulong_value);


    memset(&resp_data, 0, sizeof(resp_data));
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_SERIES_ID, &resp_data);
    printf("\n MA_DB_PROPERTY_SERIES_ID = %u \n",resp_data.ulong_value);


    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_FRIENDLY_NAME, &resp_data);
    printf("\n MA_DB_PROPERTY_FRIENDLY_NAME = %s \n",data);

        memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_EVENT_REF, &resp_data);
    printf("\n MA_DB_PROPERTY_EVENT_REF = %s \n",data);

    memset(data, 0 , sizeof(data));
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_VIEWED_FLAG, &resp_data);
    printf("\n MA_DB_PROPERTY_VIEWED_FLAG = %u \n",resp_data.bool_value);


}

static void ValidateVideoObjectProperties(MA_DB_OBJECT_HANDLE resp_handle, char *expected_str_prop,
                                          MA_DB_ULONG exp_long_prop, MA_DB_BOOL exp_bool_value)
{

    MA_DB_STATUS status;
    MA_DB_ULONG indx = 0;
    MA_DB_ULONG instance = 0;
    char data[512] = {0};
    MA_DB_REQUESTED_DATA resp_data = {0};

    MA_DB_Get_PropertyCount(resp_handle, MA_DB_PROPERTY_OBJ_ID, &instance);

    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_OBJ_ID, &resp_data);
    printf("\n Object-Id = %s \n",data);

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_PARENT_ID, &resp_data);
    printf("\n MA_DB_PROPERTY_PARENT_ID = %s \n",data);

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_TITLE, &resp_data);
    printf("\n MA_DB_PROPERTY_TITLE = %s \n",data);
    BOOST_CHECK_EQUAL(0, strcmp(data, expected_str_prop));

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_CLASS, &resp_data);
    printf("\n MA_DB_PROPERTY_CLASS = %s \n",data);
    BOOST_CHECK_EQUAL(0, strcmp(data, "object.item.videoItem"));

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_DESCRIPTION, &resp_data);
    printf("\n MA_DB_PROPERTY_DESCRIPTION = %s \n",data);
    BOOST_CHECK_EQUAL(0, strcmp(data, expected_str_prop));

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_LONG_DESCRIPTION, &resp_data);
    printf("\n MA_DB_PROPERTY_LONG_DESCRIPTION = %s \n",data);
    BOOST_CHECK_EQUAL(0, strcmp(data, expected_str_prop));

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_RES, &resp_data);
    printf("\n MA_DB_PROPERTY_RES = %s \n",data);
    BOOST_CHECK_EQUAL(0, strcmp(data, expected_str_prop));

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_UPNP_GENRE, &resp_data);
    printf("\n MA_DB_PROPERTY_UPNP_GENRE = %s \n",data);
    BOOST_CHECK_EQUAL(0, strcmp(data, expected_str_prop));

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_ACTOR, &resp_data);
    printf("\n MA_DB_PROPERTY_ACTOR = %s \n",data);
    BOOST_CHECK_EQUAL(0, strcmp(data, expected_str_prop));

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_RES_PROTOCOL_INFO, &resp_data);
    printf("\n MA_DB_PROPERTY_RES_PROTOCOL_INFO = %s \n",data);
    BOOST_CHECK_EQUAL(0, strcmp(data, expected_str_prop));


    memset(&resp_data, 0, sizeof(resp_data));
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_RES_DURATION, &resp_data);
    printf("\n MA_DB_PROPERTY_RES_DURATION = %u \n",resp_data.ulong_value);
    BOOST_CHECK_EQUAL(exp_long_prop, resp_data.ulong_value);

    memset(&resp_data, 0, sizeof(resp_data));
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_RES_BITRATE, &resp_data);
    printf("\n MA_DB_PROPERTY_RES_BITRATE = %u \n",resp_data.ulong_value);
    BOOST_CHECK_EQUAL(exp_long_prop, resp_data.ulong_value);

    memset(&resp_data, 0, sizeof(resp_data));
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_CHILD_COUNT, &resp_data);
    printf("\n MA_DB_PROPERTY_CHILD_COUNT = %u \n",resp_data.ulong_value);

    memset(&resp_data, 0, sizeof(resp_data));
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_RECORD_STATUS, &resp_data);
    printf("\n MA_DB_PROPERTY_RECORD_STATUS = %u \n",resp_data.ulong_value);
    BOOST_CHECK_EQUAL(exp_long_prop, resp_data.ulong_value);

    memset(&resp_data, 0, sizeof(resp_data));
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_CONTENT_STATUS, &resp_data);
    printf("\n MA_DB_PROPERTY_CONTENT_STATUS = %u \n",resp_data.ulong_value);
    BOOST_CHECK_EQUAL(exp_long_prop, resp_data.ulong_value);

    memset(&resp_data, 0, sizeof(resp_data));
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_BOOKING_TYPE, &resp_data);
    printf("\n MA_DB_PROPERTY_BOOKING_TYPE = %u \n",resp_data.ulong_value);
    BOOST_CHECK_EQUAL(exp_long_prop, resp_data.ulong_value);

    memset(&resp_data, 0, sizeof(resp_data));
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_BASE_TYPE, &resp_data);
    printf("\n MA_DB_PROPERTY_BASE_TYPE = %u \n",resp_data.ulong_value);
    BOOST_CHECK_EQUAL(exp_long_prop, resp_data.ulong_value);

    memset(&resp_data, 0, sizeof(resp_data));
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_SERIES_ID, &resp_data);
    printf("\n MA_DB_PROPERTY_SERIES_ID = %u \n",resp_data.ulong_value);
    BOOST_CHECK_EQUAL(exp_long_prop, resp_data.ulong_value);

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_FRIENDLY_NAME, &resp_data);
    printf("\n MA_DB_PROPERTY_FRIENDLY_NAME = %s \n",data);
    BOOST_CHECK_EQUAL(0, strcmp(data, expected_str_prop));

    memset(data, 0 , sizeof(data));
    resp_data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
    resp_data.string.string_data.plain_string.pString = data;
    resp_data.string.string_data.plain_string.string_len = sizeof(data);
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_EVENT_REF, &resp_data);
    printf("\n MA_DB_PROPERTY_EVENT_REF = %s \n",data);
    BOOST_CHECK_EQUAL(0, strcmp(data, expected_str_prop));

    memset(data, 0 , sizeof(data));
    status = MA_DB_Get_Property(resp_handle, indx, 1, MA_DB_PROPERTY_VIEWED_FLAG, &resp_data);
    printf("\n MA_DB_PROPERTY_VIEWED_FLAG = %u \n",resp_data.bool_value);
    BOOST_CHECK_EQUAL(exp_bool_value, resp_data.bool_value);

}

/* test Init and Term */
BMOCK_TEST(madb_tester,MA_DB_Init_Term_test)
{
    set_testcasename("MA_DB_Init_Term_test");
    MA_DB_STATUS ret_status = MA_DB_Init();

    BOOST_CHECK_EQUAL(ret_status, MA_DB_STATUS_OK);

    ret_status = MA_DB_Term();

    BOOST_CHECK_EQUAL(ret_status, MA_DB_STATUS_OK);
}

/* init and term multiple times */
BMOCK_TEST(madb_tester,MA_DB_Init_Term_test_multiple)
{
    set_testcasename("MA_DB_Init_Term_test_multiple");
    MA_DB_STATUS ret_status = MA_DB_Init();

    BOOST_CHECK_EQUAL(ret_status, MA_DB_STATUS_OK);

    ret_status = MA_DB_Init();

    BOOST_CHECK_EQUAL(ret_status, MA_DB_STATUS_OK);

    ret_status = MA_DB_Term();

    BOOST_CHECK_EQUAL(ret_status, MA_DB_STATUS_OK);

    ret_status = MA_DB_Term();

    BOOST_CHECK_EQUAL(ret_status, MA_DB_STATUS_OK);
}

/* Test only the write API status */
BMOCK_TEST(madb_tester, test_write_status)
{
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;
    set_testcasename("test_write_status");

    status = MA_DB_Init();
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    status = MA_DB_Write(&f_self, 1);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    status = MA_DB_Term();
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);
}

/* Test Write success by calling the handler itelf */
BMOCK_TEST(madb_tester, test_write_handler_video_sucess)
{

    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;
    DATA_UTIL_ULONG index = 0;
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_VIDEO;
    MA_DB_STATUS status;
    MA_DB_WRITE_REQ_PAYLOAD payload;
    DATA_UTIL_BOOL bool_data = DATA_UTIL_TRUE;
    DATA_UTIL_ULONG long_data = 0;
    DATA_UTIL_USHORT ushort_data = 0;
    DATA_UTIL_UBYTE byte_data = 0;
    DATA_UTIL_ULONG instance = 0;
    DATA_PROPERTY_ID property_id = DATA_UTIL_PROPERTY_DURATION;
    DATA_STRING_HANDLE string_data;

    set_testcasename("test_write_handler_video_sucess");
    status = MA_DB_Init();
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    Ma_Db_Util_Create_Def_SysString((uint8_t*)"default_str", strlen("default_str"), &string_data);

    create_mocks();

    BMOCK_NON_STRICT {
        BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(&f_self,index, &object_type));
        BMOCK_EXPECT_RETURN(ret_status,Start_Object_Retreival(&f_self,index));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Bool(&f_self,index,instance,DATA_UTIL_PROPERTY_VIEWED,&bool_data));
        BMOCK_EXPECT_RETURN(ret_status,Finish_Object_Retreival(&f_self, index));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_DURATION,&long_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_RES_BITRATE,&long_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_RECORD_STATUS,&long_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_CONTENT_STATUS,&long_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_BOOKING_TYPE,&long_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_BOOKING_SOURCE,&long_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_BASE_BOOKING_TYPE,&long_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_SERIES_ID,&long_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_OBJECT_ID,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_TITLE,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_UDN,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_RATING,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_RES,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_RES_PROTOCOL_INFO,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_EXT_EVENT_DESCR,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_EXT_EVENT_INFO,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_GENRE,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_ALBUM_ART_URI,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_ACTOR,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_DIRECTOR,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_FRIENDLY_NAME,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_LOCATOR_EVENT,&string_data));

        /* Expectations below commented as currently no property is of type byte and short */
        /*BMOCK_EXPECT_RETURN(ret_status,Get_Property_Byte(&f_self,index,instance,property_id,&byte_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Short(&f_self,index,instance,property_id,&ushort_data));*/

        BMOCK_EXPECT_RETURN(ret_status,Data_Retreival_Complete(&f_self));
    }

    BMOCK_REPLAY;

    payload.count = 1;
    payload.self = &f_self;

    Ma_Db_Write_Req_Handler(1,&payload);
    MA_DB_Term();
    BMOCK_VERIFY;
}

/* Test Write success for audio item */
BMOCK_TEST(madb_tester, test_write_handler_audio_sucess)
{
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;
    DATA_UTIL_ULONG index = 0;
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_AUDIO;
    MA_DB_STATUS status;
    MA_DB_WRITE_REQ_PAYLOAD payload;
    DATA_UTIL_BOOL bool_data = DATA_UTIL_TRUE;
    DATA_UTIL_ULONG long_data = 0;
    DATA_UTIL_USHORT ushort_data = 0;
    DATA_UTIL_UBYTE byte_data = 0;
    DATA_UTIL_ULONG instance = 0;
    DATA_PROPERTY_ID property_id = DATA_UTIL_PROPERTY_DURATION;
    DATA_STRING_HANDLE string_data;

    set_testcasename("test_write_handler_audio_sucess");

    status = MA_DB_Init();
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    Ma_Db_Util_Create_Def_SysString((uint8_t*)"default_str", strlen("default_str"), &string_data);

    create_mocks();

    BMOCK_NON_STRICT {
        BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(&f_self,index, &object_type));
        BMOCK_EXPECT_RETURN(ret_status,Start_Object_Retreival(&f_self,index));
        BMOCK_EXPECT_RETURN(ret_status,Finish_Object_Retreival(&f_self, index));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_DURATION,&long_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_RES_BITRATE,&long_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_OBJECT_ID,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_TITLE,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_UDN,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_RATING,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_RES,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_RES_PROTOCOL_INFO,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_EXT_EVENT_DESCR,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_EXT_EVENT_INFO,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_GENRE,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_ALBUM_ART_URI,&string_data));

        /* Expectations below commented as currently no property is of type byte and short */
        /*BMOCK_EXPECT_RETURN(ret_status,Get_Property_Byte(&f_self,index,instance,property_id,&byte_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Short(&f_self,index,instance,property_id,&ushort_data));*/

        BMOCK_EXPECT_RETURN(ret_status,Data_Retreival_Complete(&f_self));
    }

    BMOCK_REPLAY;

    payload.count = 1;
    payload.self = &f_self;

    Ma_Db_Write_Req_Handler(1,&payload);
    MA_DB_Term();
    BMOCK_VERIFY;
}

/* Test Write for multiple video objects */
BMOCK_TEST(madb_tester, test_multiple_write_video_success)
{
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_VIDEO;
    MA_DB_STATUS status;
    MA_DB_WRITE_REQ_PAYLOAD payload;
    DATA_UTIL_BOOL bool_data = DATA_UTIL_TRUE;
    DATA_UTIL_ULONG long_data = 0;
    DATA_UTIL_USHORT ushort_data = 0;
    DATA_UTIL_UBYTE byte_data = 0;
    DATA_UTIL_ULONG instance = 0;
    DATA_STRING_HANDLE string_data;
    MA_DB_ULONG no_of_rows = 5;
    MA_DB_ULONG index = 0;

    set_testcasename("test_multiple_write_video_success");

    status = MA_DB_Init();
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    BMOCK_CREATE_MOCK("enum data_util_status Get_Object_Type(struct data_util_response *,unsigned long,enum data_util_object_type *)");
    BMOCK_CREATE_MOCK("enum data_util_status Start_Object_Retreival(struct data_util_response *,unsigned long)");
    BMOCK_CREATE_MOCK("enum data_util_status Finish_Object_Retreival(struct data_util_response *,unsigned long)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Num_Instance(struct data_util_response *,unsigned long,enum data_property_id,unsigned long *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Byte(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,unsigned char *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Short(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,unsigned short *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Long(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,unsigned long *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Bool(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,enum DATA_UTIL_bool *)");
    BMOCK_CREATE_MOCK("enum data_util_status Data_Retreival_Complete(struct data_util_response *)");

    BMOCK_NON_STRICT {
        for(index = 0;index<no_of_rows; index++)
        {
            BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(&f_self,index,&object_type));
            BMOCK_EXPECT_RETURN(ret_status,Start_Object_Retreival(&f_self,index));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Bool(&f_self,index,instance,DATA_UTIL_PROPERTY_VIEWED,&bool_data));
            BMOCK_EXPECT_RETURN(ret_status,Finish_Object_Retreival(&f_self, index));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_DURATION,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_RES_BITRATE,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_RECORD_STATUS,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_CONTENT_STATUS,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_BOOKING_TYPE,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_BOOKING_SOURCE,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_BASE_BOOKING_TYPE,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_SERIES_ID,&long_data));
        }
    }

    BMOCK_EXPECT_RETURN(ret_status,Data_Retreival_Complete(&f_self));

    BMOCK_REPLAY;

    payload.count = no_of_rows;
    payload.self = &f_self;

    Ma_Db_Write_Req_Handler(no_of_rows,&payload);
    MA_DB_Term();
    BMOCK_VERIFY;
}

/* Test multiple audio items write */
BMOCK_TEST(madb_tester, test_write_multiple_audio_sucess)
{

    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;
    DATA_UTIL_ULONG index = 0;
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_AUDIO;
    MA_DB_STATUS status;
    MA_DB_WRITE_REQ_PAYLOAD payload;
    DATA_UTIL_BOOL bool_data = DATA_UTIL_TRUE;
    DATA_UTIL_ULONG long_data = 0;
    DATA_UTIL_USHORT ushort_data = 0;
    DATA_UTIL_UBYTE byte_data = 0;
    DATA_UTIL_ULONG instance = 0;
    DATA_PROPERTY_ID property_id = DATA_UTIL_PROPERTY_DURATION;
    DATA_STRING_HANDLE string_data;
    MA_DB_ULONG no_of_rows = 5;

    set_testcasename("test_write_multiple_audio_sucess");
    status = MA_DB_Init();
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    BMOCK_CREATE_MOCK("enum data_util_status Get_Object_Type(struct data_util_response *,unsigned long,enum data_util_object_type *)");
    BMOCK_CREATE_MOCK("enum data_util_status Start_Object_Retreival(struct data_util_response *,unsigned long)");
    BMOCK_CREATE_MOCK("enum data_util_status Finish_Object_Retreival(struct data_util_response *,unsigned long)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Num_Instance(struct data_util_response *,unsigned long,enum data_property_id,unsigned long *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Byte(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,unsigned char *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Short(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,unsigned short *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Long(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,unsigned long *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Bool(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,enum DATA_UTIL_bool *)");
    BMOCK_CREATE_MOCK("enum data_util_status Data_Retreival_Complete(struct data_util_response *)");


    BMOCK_NON_STRICT {
        for(index = 0; index <no_of_rows; index++)
        {
            BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(&f_self,index, &object_type));
            BMOCK_EXPECT_RETURN(ret_status,Start_Object_Retreival(&f_self,index));
            BMOCK_EXPECT_RETURN(ret_status,Finish_Object_Retreival(&f_self, index));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_DURATION,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_RES_BITRATE,&long_data));
        }
    }

    BMOCK_EXPECT_RETURN(ret_status,Data_Retreival_Complete(&f_self));

    BMOCK_REPLAY;

    payload.count = no_of_rows;
    payload.self = &f_self;

    Ma_Db_Write_Req_Handler(no_of_rows,&payload);

    MA_DB_Term();

    BMOCK_VERIFY;
}

/* test multiple objects write with mixed object types */
BMOCK_TEST(madb_tester, test_write_multiple_mixed_objects_sucess)
{

    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;
    DATA_UTIL_ULONG index = 0;
    DATA_UTIL_OBJECT_TYPE audio_object_type = DATA_UTIL_OBJECT_TYPE_AUDIO;
    DATA_UTIL_OBJECT_TYPE video_object_type = DATA_UTIL_OBJECT_TYPE_VIDEO;
    MA_DB_STATUS status;
    MA_DB_WRITE_REQ_PAYLOAD payload;
    DATA_UTIL_BOOL bool_data = DATA_UTIL_TRUE;
    DATA_UTIL_ULONG long_data = 0;
    DATA_UTIL_USHORT ushort_data = 0;
    DATA_UTIL_UBYTE byte_data = 0;
    DATA_UTIL_ULONG instance = 0;
    DATA_PROPERTY_ID property_id = DATA_UTIL_PROPERTY_DURATION;
    DATA_STRING_HANDLE string_data;
    MA_DB_ULONG no_of_rows = 5;

    set_testcasename("test_write_multiple_mixed_objects_sucess");

    status = MA_DB_Init();
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    BMOCK_CREATE_MOCK("enum data_util_status Get_Object_Type(struct data_util_response *,unsigned long,enum data_util_object_type *)");
    BMOCK_CREATE_MOCK("enum data_util_status Start_Object_Retreival(struct data_util_response *,unsigned long)");
    BMOCK_CREATE_MOCK("enum data_util_status Finish_Object_Retreival(struct data_util_response *,unsigned long)");
    BMOCK_CREATE_MOCK("enum data_util_status Data_Retreival_Complete(struct data_util_response *)");


    BMOCK_NON_STRICT {
        for(index = 0; index <no_of_rows; index++)
        {
            if(index%2)
            {
                BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(&f_self,index, &audio_object_type));
            }
            else
            {
                BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(&f_self,index, &video_object_type));
            }
            BMOCK_EXPECT_RETURN(ret_status,Start_Object_Retreival(&f_self,index));
            BMOCK_EXPECT_RETURN(ret_status,Finish_Object_Retreival(&f_self, index));
         }
    }

    BMOCK_EXPECT_RETURN(ret_status,Data_Retreival_Complete(&f_self));

    BMOCK_REPLAY;

    payload.count = no_of_rows;
    payload.self = &f_self;

    Ma_Db_Write_Req_Handler(no_of_rows,&payload);

    MA_DB_Term();

    BMOCK_VERIFY;
}

/* GetObjectList Video Item Type */
BMOCK_TEST(madb_tester, test_get_object_list_video_success)
{
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;
    DATA_UTIL_ULONG index = 0;
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_VIDEO;
    MA_DB_STATUS status;
    MA_DB_WRITE_REQ_PAYLOAD payload;
    DATA_STRING_HANDLE string_data;
    MA_DB_OBJ_LIST_REQUEST_INFO req_info;
    MA_DB_FILTER_PARAMS filter_params;
    MA_DB_ULONG actual_count = 0;
    MA_DB_ULONG total_count = 0;
    MA_DB_OBJECT_HANDLE obj_handle;

    set_testcasename("test_get_object_list_video_success");
    status = MA_DB_Init();
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    create_mocks();

    create_video_write_expectations();

    BMOCK_REPLAY;

    payload.count = 1;
    payload.self = &f_self;

    Ma_Db_Write_Req_Handler(1, &payload);

    memset(&req_info, 0 , sizeof(req_info));
    req_info.object_type = MA_DB_CDS_VIDEO_ITEM;
    req_info.req_indx = 0;
    req_info.request_count = MAX_ULONG_VALUE;
    req_info.num_of_filter_params = 1;
    filter_params.property = MA_DB_PROPERTY_EVENT_REF;
    filter_params.request_value.string.string_type = MA_DB_STRING_TYPE_SYSTEM_STRING;

    req_info.filter_params = &filter_params;

    Ma_Db_Util_Create_Def_SysString((uint8_t*)"default_str", strlen("default_str"),
                                    &(filter_params.request_value.string.string_data.system_string));

    status  = MA_DB_Get_ObjectList(&req_info);

    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    status = MA_DB_Get_ObjectCount(req_info.resp_handle, &actual_count, &total_count);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);
    BOOST_CHECK_EQUAL(actual_count, 1);
    BOOST_CHECK_EQUAL(total_count, 1);

    status = MA_DB_Get_ObjectHandles(req_info.resp_handle, 0, 1, &obj_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    PrintObjectProperties(obj_handle);

    status = MA_DB_Destroy_Response(req_info.resp_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    MA_DB_Term();

    BMOCK_VERIFY;
}

/* GetObjectList audio item type */
BMOCK_TEST(madb_tester, test_get_object_list_audio_success)
{
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;
    DATA_UTIL_ULONG index = 0;
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_AUDIO;
    MA_DB_STATUS status;
    MA_DB_WRITE_REQ_PAYLOAD payload;
    DATA_STRING_HANDLE string_data;
    MA_DB_OBJ_LIST_REQUEST_INFO req_info;
    MA_DB_FILTER_PARAMS filter_params;
    MA_DB_ULONG actual_count = 0;
    MA_DB_ULONG total_count = 0;
    MA_DB_OBJECT_HANDLE obj_handle;

    set_testcasename("test_get_object_list_audio_success");
    status = MA_DB_Init();
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    create_mocks();

    Create_Audio_Write_Expectations();

    BMOCK_REPLAY;

    payload.count = 1;
    payload.self = &f_self;

    Ma_Db_Write_Req_Handler(1, &payload);

    memset(&req_info, 0 , sizeof(req_info));
    req_info.object_type = MA_DB_CDS_AUDIO_ITEM;
    req_info.req_indx = 0;
    req_info.request_count = MAX_ULONG_VALUE;
    req_info.num_of_filter_params = 1;
    filter_params.property = MA_DB_PROPERTY_LONG_DESCRIPTION;
    filter_params.request_value.string.string_type = MA_DB_STRING_TYPE_SYSTEM_STRING;

    req_info.filter_params = &filter_params;

    Ma_Db_Util_Create_Def_SysString((uint8_t*)"default_str", strlen("default_str"),
                                    &(filter_params.request_value.string.string_data.system_string));

    status  = MA_DB_Get_ObjectList(&req_info);

    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    status = MA_DB_Get_ObjectCount(req_info.resp_handle, &actual_count, &total_count);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);
    BOOST_CHECK_EQUAL(actual_count, 1);
    BOOST_CHECK_EQUAL(total_count, 1);

    status = MA_DB_Get_ObjectHandles(req_info.resp_handle, 0, 1, &obj_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    PrintObjectProperties(obj_handle);

    status = MA_DB_Destroy_Response(req_info.resp_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    MA_DB_Term();

    BMOCK_VERIFY;
}

/* Get Object list actual count greater than request count */
BMOCK_TEST(madb_tester, test_get_object_list_actual_gt_req)
{
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;
    DATA_UTIL_ULONG index = 0;
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_VIDEO;
    MA_DB_STATUS status;
    MA_DB_WRITE_REQ_PAYLOAD payload;
    DATA_STRING_HANDLE string_data;
    MA_DB_OBJ_LIST_REQUEST_INFO req_info;
    MA_DB_FILTER_PARAMS filter_params;
    MA_DB_ULONG actual_count = 0;
    MA_DB_ULONG total_count = 0;
    MA_DB_OBJECT_HANDLE obj_handle;
    DATA_UTIL_ULONG instance = 0;
    DATA_UTIL_BOOL bool_data = DATA_UTIL_TRUE;
    DATA_UTIL_ULONG long_data = 0;
    DATA_UTIL_USHORT ushort_data = 0;
    DATA_UTIL_UBYTE byte_data = 0;
    MA_DB_ULONG no_of_rows = 2;

    set_testcasename("test_get_object_list_actual_gt_req");

    status = MA_DB_Init();
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    BMOCK_CREATE_MOCK("enum data_util_status Get_Object_Type(struct data_util_response *,unsigned long,enum data_util_object_type *)");
    BMOCK_CREATE_MOCK("enum data_util_status Start_Object_Retreival(struct data_util_response *,unsigned long)");
    BMOCK_CREATE_MOCK("enum data_util_status Finish_Object_Retreival(struct data_util_response *,unsigned long)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Num_Instance(struct data_util_response *,unsigned long,enum data_property_id,unsigned long *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Byte(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,unsigned char *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Short(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,unsigned short *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Long(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,unsigned long *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Bool(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,enum DATA_UTIL_bool *)");
    BMOCK_CREATE_MOCK("enum data_util_status Data_Retreival_Complete(struct data_util_response *)");

    BMOCK_NON_STRICT {
        for(index = 0;index<no_of_rows; index++)
        {
            BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(&f_self,index, &object_type));
            BMOCK_EXPECT_RETURN(ret_status,Start_Object_Retreival(&f_self,index));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Bool(&f_self,index,instance,DATA_UTIL_PROPERTY_VIEWED,&bool_data));
            BMOCK_EXPECT_RETURN(ret_status,Finish_Object_Retreival(&f_self, index));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_DURATION,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_RES_BITRATE,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_RECORD_STATUS,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_CONTENT_STATUS,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_BOOKING_TYPE,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_BOOKING_SOURCE,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_BASE_BOOKING_TYPE,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_SERIES_ID,&long_data));
        }
    }

    BMOCK_EXPECT_RETURN(ret_status,Data_Retreival_Complete(&f_self));

    BMOCK_REPLAY;

    payload.count = no_of_rows;
    payload.self = &f_self;

    Ma_Db_Write_Req_Handler(1, &payload);

    memset(&req_info, 0 , sizeof(req_info));
    req_info.object_type = MA_DB_CDS_VIDEO_ITEM;
    req_info.req_indx = 0;
    req_info.request_count = 1;
    req_info.num_of_filter_params = 1;
    filter_params.property = MA_DB_PROPERTY_EVENT_REF;
    filter_params.request_value.string.string_type = MA_DB_STRING_TYPE_SYSTEM_STRING;

    req_info.filter_params = &filter_params;

    Ma_Db_Util_Create_Def_SysString((uint8_t*)"default_str", strlen("default_str"),
                                    &(filter_params.request_value.string.string_data.system_string));

    status  = MA_DB_Get_ObjectList(&req_info);

    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    status = MA_DB_Get_ObjectCount(req_info.resp_handle, &actual_count, &total_count);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);
    BOOST_CHECK_EQUAL(actual_count, 1);
    BOOST_CHECK_EQUAL(total_count, no_of_rows);

    status = MA_DB_Get_ObjectHandles(req_info.resp_handle, 0, 1, &obj_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    PrintObjectProperties(obj_handle);

    status = MA_DB_Destroy_Response(req_info.resp_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    /* Change req_indx and query again */
    req_info.req_indx = 1;
    req_info.request_count = 1;

    status  = MA_DB_Get_ObjectList(&req_info);

    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    status = MA_DB_Get_ObjectCount(req_info.resp_handle, &actual_count, &total_count);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);
    BOOST_CHECK_EQUAL(actual_count, 1);
    BOOST_CHECK_EQUAL(total_count, no_of_rows);

    status = MA_DB_Get_ObjectHandles(req_info.resp_handle, 0, 1, &obj_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    PrintObjectProperties(obj_handle);

    status = MA_DB_Destroy_Response(req_info.resp_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    MA_DB_Term();

    BMOCK_VERIFY;
}

/* Get Object list actual count less than request count */
BMOCK_TEST(madb_tester, test_get_object_list_actual_lt_req)
{
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;
    DATA_UTIL_ULONG index = 0;
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_VIDEO;
    MA_DB_STATUS status;
    MA_DB_WRITE_REQ_PAYLOAD payload;
    DATA_STRING_HANDLE string_data;
    MA_DB_OBJ_LIST_REQUEST_INFO req_info;
    MA_DB_FILTER_PARAMS filter_params;
    MA_DB_ULONG actual_count = 0;
    MA_DB_ULONG total_count = 0;
    MA_DB_OBJECT_HANDLE obj_handle[2];
    DATA_UTIL_ULONG instance = 0;
    DATA_UTIL_BOOL bool_data = DATA_UTIL_TRUE;
    DATA_UTIL_ULONG long_data = 0;
    DATA_UTIL_USHORT ushort_data = 0;
    DATA_UTIL_UBYTE byte_data = 0;
    MA_DB_ULONG no_of_rows = 2;

    set_testcasename("test_get_object_list_actual_lt_req");

    status = MA_DB_Init();
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    BMOCK_CREATE_MOCK("enum data_util_status Get_Object_Type(struct data_util_response *,unsigned long,enum data_util_object_type *)");
    BMOCK_CREATE_MOCK("enum data_util_status Start_Object_Retreival(struct data_util_response *,unsigned long)");
    BMOCK_CREATE_MOCK("enum data_util_status Finish_Object_Retreival(struct data_util_response *,unsigned long)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Num_Instance(struct data_util_response *,unsigned long,enum data_property_id,unsigned long *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Byte(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,unsigned char *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Short(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,unsigned short *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Long(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,unsigned long *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Bool(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,enum DATA_UTIL_bool *)");
    BMOCK_CREATE_MOCK("enum data_util_status Data_Retreival_Complete(struct data_util_response *)");

    BMOCK_NON_STRICT {
        for(index = 0;index<no_of_rows; index++)
        {
            BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(&f_self,index, &object_type));
            BMOCK_EXPECT_RETURN(ret_status,Start_Object_Retreival(&f_self,index));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Bool(&f_self,index,instance,DATA_UTIL_PROPERTY_VIEWED,&bool_data));
            BMOCK_EXPECT_RETURN(ret_status,Finish_Object_Retreival(&f_self, index));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_DURATION,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_RES_BITRATE,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_RECORD_STATUS,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_CONTENT_STATUS,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_BOOKING_TYPE,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_BOOKING_SOURCE,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_BASE_BOOKING_TYPE,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_SERIES_ID,&long_data));
        }
    }

    BMOCK_EXPECT_RETURN(ret_status,Data_Retreival_Complete(&f_self));

    BMOCK_REPLAY;

    payload.count = no_of_rows;
    payload.self = &f_self;

    Ma_Db_Write_Req_Handler(1, &payload);

    memset(&req_info, 0 , sizeof(req_info));
    req_info.object_type = MA_DB_CDS_VIDEO_ITEM;
    req_info.req_indx = 0;
    req_info.request_count = 5;
    req_info.num_of_filter_params = 1;
    filter_params.property = MA_DB_PROPERTY_EVENT_REF;
    filter_params.request_value.string.string_type = MA_DB_STRING_TYPE_SYSTEM_STRING;

    req_info.filter_params = &filter_params;

    Ma_Db_Util_Create_Def_SysString((uint8_t*)"default_str", strlen("default_str"),
                                    &(filter_params.request_value.string.string_data.system_string));

    status  = MA_DB_Get_ObjectList(&req_info);

    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    status = MA_DB_Get_ObjectCount(req_info.resp_handle, &actual_count, &total_count);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);
    BOOST_CHECK_EQUAL(actual_count, 2);
    BOOST_CHECK_EQUAL(total_count, no_of_rows);

    status = MA_DB_Get_ObjectHandles(req_info.resp_handle, 0, 2, obj_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    PrintObjectProperties(obj_handle[0]);
    PrintObjectProperties(obj_handle[1]);

    status = MA_DB_Destroy_Response(req_info.resp_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    MA_DB_Term();

    BMOCK_VERIFY;
}

/* Get Object list request count greater than max supported */
BMOCK_TEST(madb_tester, test_get_object_list_req_gt_max)
{
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;
    DATA_UTIL_ULONG index = 0;
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_VIDEO;
    MA_DB_STATUS status;
    MA_DB_WRITE_REQ_PAYLOAD payload;
    DATA_STRING_HANDLE string_data;
    MA_DB_OBJ_LIST_REQUEST_INFO req_info;
    MA_DB_FILTER_PARAMS filter_params;
    MA_DB_ULONG actual_count = 0;
    MA_DB_ULONG total_count = 0;
    MA_DB_OBJECT_HANDLE obj_handle[30];
    DATA_UTIL_ULONG instance = 0;
    DATA_UTIL_BOOL bool_data = DATA_UTIL_TRUE;
    DATA_UTIL_ULONG long_data = 0;
    DATA_UTIL_USHORT ushort_data = 0;
    DATA_UTIL_UBYTE byte_data = 0;
    MA_DB_ULONG no_of_rows = 35;

    set_testcasename("test_get_object_list_req_gt_max");

    status = MA_DB_Init();
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    BMOCK_CREATE_MOCK("enum data_util_status Get_Object_Type(struct data_util_response *,unsigned long,enum data_util_object_type *)");
    BMOCK_CREATE_MOCK("enum data_util_status Start_Object_Retreival(struct data_util_response *,unsigned long)");
    BMOCK_CREATE_MOCK("enum data_util_status Finish_Object_Retreival(struct data_util_response *,unsigned long)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Num_Instance(struct data_util_response *,unsigned long,enum data_property_id,unsigned long *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Byte(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,unsigned char *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Short(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,unsigned short *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Long(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,unsigned long *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Bool(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,enum DATA_UTIL_bool *)");
    BMOCK_CREATE_MOCK("enum data_util_status Data_Retreival_Complete(struct data_util_response *)");

    BMOCK_NON_STRICT {
        for(index = 0;index<no_of_rows; index++)
        {
            BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(&f_self,index, &object_type));
            BMOCK_EXPECT_RETURN(ret_status,Start_Object_Retreival(&f_self,index));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Bool(&f_self,index,instance,DATA_UTIL_PROPERTY_VIEWED,&bool_data));
            BMOCK_EXPECT_RETURN(ret_status,Finish_Object_Retreival(&f_self, index));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_DURATION,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_RES_BITRATE,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_RECORD_STATUS,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_CONTENT_STATUS,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_BOOKING_TYPE,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_BOOKING_SOURCE,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_BASE_BOOKING_TYPE,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_SERIES_ID,&long_data));
        }
    }

    BMOCK_EXPECT_RETURN(ret_status,Data_Retreival_Complete(&f_self));

    BMOCK_REPLAY;

    payload.count = no_of_rows;
    payload.self = &f_self;

    Ma_Db_Write_Req_Handler(1, &payload);

    memset(&req_info, 0 , sizeof(req_info));
    req_info.object_type = MA_DB_CDS_VIDEO_ITEM;
    req_info.req_indx = 0;
    req_info.request_count = 35;
    req_info.num_of_filter_params = 1;
    filter_params.property = MA_DB_PROPERTY_EVENT_REF;
    filter_params.request_value.string.string_type = MA_DB_STRING_TYPE_SYSTEM_STRING;

    req_info.filter_params = &filter_params;

    Ma_Db_Util_Create_Def_SysString((uint8_t*)"default_str", strlen("default_str"),
                                    &(filter_params.request_value.string.string_data.system_string));

    status  = MA_DB_Get_ObjectList(&req_info);

    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    status = MA_DB_Get_ObjectCount(req_info.resp_handle, &actual_count, &total_count);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);
    BOOST_CHECK_EQUAL(actual_count, 30);
    BOOST_CHECK_EQUAL(total_count, no_of_rows);

    status = MA_DB_Get_ObjectHandles(req_info.resp_handle, 0, 30, obj_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    status = MA_DB_Destroy_Response(req_info.resp_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    /* Modify start index and query for the remaining objects */

    memset(&req_info, 0 , sizeof(req_info));
    req_info.object_type = MA_DB_CDS_VIDEO_ITEM;
    req_info.req_indx = 30;
    req_info.request_count = 5;
    req_info.num_of_filter_params = 1;
    filter_params.property = MA_DB_PROPERTY_EVENT_REF;
    filter_params.request_value.string.string_type = MA_DB_STRING_TYPE_SYSTEM_STRING;

    req_info.filter_params = &filter_params;

    Ma_Db_Util_Create_Def_SysString((uint8_t*)"default_str", strlen("default_str"),
                                    &(filter_params.request_value.string.string_data.system_string));

    status  = MA_DB_Get_ObjectList(&req_info);

    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    status = MA_DB_Get_ObjectCount(req_info.resp_handle, &actual_count, &total_count);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);
    BOOST_CHECK_EQUAL(actual_count, 5);
    BOOST_CHECK_EQUAL(total_count, no_of_rows);

    status = MA_DB_Get_ObjectHandles(req_info.resp_handle, 0, 5, obj_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    status = MA_DB_Destroy_Response(req_info.resp_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    MA_DB_Term();

    BMOCK_VERIFY;
}

/* Get Object list multiple results  */
BMOCK_TEST(madb_tester, test_get_object_multiple_results)
{
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;
    DATA_UTIL_ULONG index = 0;
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_VIDEO;
    MA_DB_STATUS status;
    MA_DB_WRITE_REQ_PAYLOAD payload;
    DATA_STRING_HANDLE string_data;
    MA_DB_OBJ_LIST_REQUEST_INFO req_info;
    MA_DB_FILTER_PARAMS filter_params;
    MA_DB_ULONG actual_count = 0;
    MA_DB_ULONG total_count = 0;
    MA_DB_OBJECT_HANDLE obj_handle[5];
    DATA_UTIL_ULONG instance = 0;
    DATA_UTIL_BOOL bool_data = DATA_UTIL_TRUE;
    DATA_UTIL_ULONG long_data = 0;
    DATA_UTIL_USHORT ushort_data = 0;
    DATA_UTIL_UBYTE byte_data = 0;
    MA_DB_ULONG no_of_rows = 5;

    set_testcasename("test_get_object_multiple_results");

    status = MA_DB_Init();
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    BMOCK_CREATE_MOCK("enum data_util_status Get_Object_Type(struct data_util_response *,unsigned long,enum data_util_object_type *)");
    BMOCK_CREATE_MOCK("enum data_util_status Start_Object_Retreival(struct data_util_response *,unsigned long)");
    BMOCK_CREATE_MOCK("enum data_util_status Finish_Object_Retreival(struct data_util_response *,unsigned long)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Num_Instance(struct data_util_response *,unsigned long,enum data_property_id,unsigned long *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Byte(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,unsigned char *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Short(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,unsigned short *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Long(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,unsigned long *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Bool(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,enum DATA_UTIL_bool *)");
    BMOCK_CREATE_MOCK("enum data_util_status Data_Retreival_Complete(struct data_util_response *)");

    BMOCK_NON_STRICT {
        for(index = 0;index<no_of_rows; index++)
        {
            BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(&f_self,index, &object_type));
            BMOCK_EXPECT_RETURN(ret_status,Start_Object_Retreival(&f_self,index));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Bool(&f_self,index,instance,DATA_UTIL_PROPERTY_VIEWED,&bool_data));
            BMOCK_EXPECT_RETURN(ret_status,Finish_Object_Retreival(&f_self, index));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_DURATION,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_RES_BITRATE,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_RECORD_STATUS,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_CONTENT_STATUS,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_BOOKING_TYPE,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_BOOKING_SOURCE,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_BASE_BOOKING_TYPE,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_SERIES_ID,&long_data));
        }
    }

    BMOCK_EXPECT_RETURN(ret_status,Data_Retreival_Complete(&f_self));

    BMOCK_REPLAY;

    payload.count = no_of_rows;
    payload.self = &f_self;

    Ma_Db_Write_Req_Handler(1, &payload);

    memset(&req_info, 0 , sizeof(req_info));
    req_info.object_type = MA_DB_CDS_VIDEO_ITEM;
    req_info.req_indx = 0;
    req_info.request_count = no_of_rows;
    req_info.num_of_filter_params = 1;
    filter_params.property = MA_DB_PROPERTY_EVENT_REF;
    filter_params.request_value.string.string_type = MA_DB_STRING_TYPE_SYSTEM_STRING;

    req_info.filter_params = &filter_params;

    Ma_Db_Util_Create_Def_SysString((uint8_t*)"default_str", strlen("default_str"),
                                    &(filter_params.request_value.string.string_data.system_string));

    status  = MA_DB_Get_ObjectList(&req_info);

    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    status = MA_DB_Get_ObjectCount(req_info.resp_handle, &actual_count, &total_count);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);
    BOOST_CHECK_EQUAL(actual_count, no_of_rows);
    BOOST_CHECK_EQUAL(total_count, no_of_rows);

    status = MA_DB_Get_ObjectHandles(req_info.resp_handle, 0, no_of_rows, obj_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    for(index = 0; index <no_of_rows; index++)
    {
        PrintObjectProperties(obj_handle[index]);
    }

    status = MA_DB_Destroy_Response(req_info.resp_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    MA_DB_Term();

    BMOCK_VERIFY;
}

/* Write/ read and validate data */
BMOCK_TEST(madb_tester, test_write_read_validate_video_data)
{
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;
    DATA_UTIL_ULONG index = 0;
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_VIDEO;
    MA_DB_STATUS status;
    MA_DB_WRITE_REQ_PAYLOAD payload;
    DATA_STRING_HANDLE string_data;
    MA_DB_OBJ_LIST_REQUEST_INFO req_info;
    MA_DB_FILTER_PARAMS filter_params;
    MA_DB_ULONG actual_count = 0;
    MA_DB_ULONG total_count = 0;
    MA_DB_OBJECT_HANDLE obj_handle[5];
    DATA_UTIL_ULONG instance = 0;
    DATA_UTIL_BOOL bool_data = DATA_UTIL_TRUE;
    DATA_UTIL_ULONG long_data = 0;
    DATA_UTIL_USHORT ushort_data = 0;
    DATA_UTIL_UBYTE byte_data = 0;
    MA_DB_ULONG no_of_rows = 5;

    set_testcasename("test_write_read_validate_video_data");

    status = MA_DB_Init();
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    BMOCK_CREATE_MOCK("enum data_util_status Get_Object_Type(struct data_util_response *,unsigned long,enum data_util_object_type *)");
    BMOCK_CREATE_MOCK("enum data_util_status Start_Object_Retreival(struct data_util_response *,unsigned long)");
    BMOCK_CREATE_MOCK("enum data_util_status Finish_Object_Retreival(struct data_util_response *,unsigned long)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Num_Instance(struct data_util_response *,unsigned long,enum data_property_id,unsigned long *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Byte(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,unsigned char *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Short(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,unsigned short *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Long(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,unsigned long *)");
    BMOCK_CREATE_MOCK("enum data_util_status Get_Property_Bool(struct data_util_response *,unsigned long,unsigned long,enum data_property_id,enum DATA_UTIL_bool *)");
    BMOCK_CREATE_MOCK("enum data_util_status Data_Retreival_Complete(struct data_util_response *)");

    BMOCK_NON_STRICT {
        for(index = 0;index<no_of_rows; index++)
        {
            long_data = index;
            BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(&f_self,index, &object_type));
            BMOCK_EXPECT_RETURN(ret_status,Start_Object_Retreival(&f_self,index));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Bool(&f_self,index,instance,DATA_UTIL_PROPERTY_VIEWED,&bool_data));
            BMOCK_EXPECT_RETURN(ret_status,Finish_Object_Retreival(&f_self, index));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_DURATION,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_RES_BITRATE,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_RECORD_STATUS,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_CONTENT_STATUS,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_BOOKING_TYPE,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_BOOKING_SOURCE,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_BASE_BOOKING_TYPE,&long_data));
            BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_SERIES_ID,&long_data));
        }
    }

    BMOCK_EXPECT_RETURN(ret_status,Data_Retreival_Complete(&f_self));

    BMOCK_REPLAY;

    payload.count = no_of_rows;
    payload.self = &f_self;

    Ma_Db_Write_Req_Handler(1, &payload);

    memset(&req_info, 0 , sizeof(req_info));
    req_info.object_type = MA_DB_CDS_VIDEO_ITEM;
    req_info.req_indx = 0;
    req_info.request_count = no_of_rows;
    req_info.num_of_filter_params = 1;
    filter_params.property = MA_DB_PROPERTY_EVENT_REF;
    filter_params.request_value.string.string_type = MA_DB_STRING_TYPE_SYSTEM_STRING;

    req_info.filter_params = &filter_params;

    Ma_Db_Util_Create_Def_SysString((uint8_t*)"default_str", strlen("default_str"),
                                    &(filter_params.request_value.string.string_data.system_string));

    status  = MA_DB_Get_ObjectList(&req_info);

    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    status = MA_DB_Get_ObjectCount(req_info.resp_handle, &actual_count, &total_count);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);
    BOOST_CHECK_EQUAL(actual_count, no_of_rows);
    BOOST_CHECK_EQUAL(total_count, no_of_rows);

    status = MA_DB_Get_ObjectHandles(req_info.resp_handle, 0, no_of_rows, obj_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    for(index = 0; index <no_of_rows; index++)
    {
        ValidateVideoObjectProperties(obj_handle[index],"default_str", index, (MA_DB_BOOL)bool_data);
    }

    status = MA_DB_Destroy_Response(req_info.resp_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    MA_DB_Term();

    BMOCK_VERIFY;
}

/* Invalid arguments test */
BMOCK_TEST(madb_tester, test_get_object_list_invalid_params)
{
    MA_DB_STATUS status;
    MA_DB_OBJ_LIST_REQUEST_INFO req_info;
    MA_DB_FILTER_PARAMS filter_params;
    
    set_testcasename("test_get_object_list_invalid_params");
    
    MA_DB_Init();

    memset(&req_info, 0 , sizeof(req_info));
    req_info.filter_params = NULL;    /* Set filter params as NULL */

    status = MA_DB_Get_ObjectList(&req_info);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_INVALID_ARGUMENTS);

    memset(&req_info, 0 , sizeof(req_info));
    req_info.object_type = MA_DB_CDS_VIDEO_ITEM;
    req_info.req_indx = 0;
    req_info.request_count = 1;
    req_info.num_of_filter_params = 0;  /* Set num of filter params to 0*/
    filter_params.property = MA_DB_PROPERTY_EVENT_REF;
    filter_params.request_value.string.string_type = MA_DB_STRING_TYPE_SYSTEM_STRING;

    req_info.filter_params = &filter_params;

    Ma_Db_Util_Create_Def_SysString((uint8_t*)"default_str", strlen("default_str"),
                                    &(filter_params.request_value.string.string_data.system_string));

    status = MA_DB_Get_ObjectList(&req_info);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_INVALID_ARGUMENTS);

    memset(&req_info, 0 , sizeof(req_info));
    req_info.object_type = MA_DB_CDS_CONTAINER; /* Container is a invalid object type */
    req_info.req_indx = 0;
    req_info.request_count = 1;
    req_info.num_of_filter_params = 1;  
    filter_params.property = MA_DB_PROPERTY_EVENT_REF;
    filter_params.request_value.string.string_type = MA_DB_STRING_TYPE_SYSTEM_STRING;

    req_info.filter_params = &filter_params;

    Ma_Db_Util_Create_Def_SysString((uint8_t*)"default_str", strlen("default_str"),
                                    &(filter_params.request_value.string.string_data.system_string));
    
    status = MA_DB_Get_ObjectList(&req_info);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_INVALID_ARGUMENTS);

    memset(&req_info, 0 , sizeof(req_info));
    req_info.object_type = MA_DB_CDS_UNDEF;
    req_info.req_indx = 0;
    req_info.request_count = 1;
    req_info.num_of_filter_params = 1;  
    filter_params.property = MA_DB_PROPERTY_EVENT_REF;
    filter_params.request_value.string.string_type = MA_DB_STRING_TYPE_SYSTEM_STRING;

    req_info.filter_params = &filter_params;

    Ma_Db_Util_Create_Def_SysString((uint8_t*)"default_str", strlen("default_str"),
                                    &(filter_params.request_value.string.string_data.system_string));
    
    status = MA_DB_Get_ObjectList(&req_info);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_INVALID_ARGUMENTS);

    MA_DB_Term();
}

/* test write start retreival call failed */
BMOCK_TEST(madb_tester, test_write_start_retreival_failed)
{

    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;
    DATA_UTIL_ULONG index = 0;
    MA_DB_STATUS status;
    MA_DB_WRITE_REQ_PAYLOAD payload;
   
    set_testcasename("test_write_start_retreival_failed");

    status = MA_DB_Init();
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    create_mocks();
    
    BMOCK_EXPECT_RETURN(DATA_UTIL_STATUS_ERROR,Start_Object_Retreival(&f_self,index));  
    BMOCK_EXPECT_RETURN(ret_status,Data_Retreival_Complete(&f_self));
    
    BMOCK_REPLAY;

    payload.count = 1;
    payload.self = &f_self;

    Ma_Db_Write_Req_Handler(1,&payload);
    MA_DB_Term();
    BMOCK_VERIFY;
}

/* test write get object type failed */
BMOCK_TEST(madb_tester, test_write_handler_get_object_type_fails)
{

    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;
    DATA_UTIL_ULONG index = 0;
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_VIDEO;
    MA_DB_STATUS status;
    MA_DB_WRITE_REQ_PAYLOAD payload;
    
    set_testcasename("test_write_handler_get_object_type_fails");

    status = MA_DB_Init();
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    create_mocks();

    BMOCK_EXPECT_RETURN(ret_status,Start_Object_Retreival(&f_self,index));        
    BMOCK_EXPECT_RETURN(DATA_UTIL_STATUS_ERROR,Get_Object_Type(&f_self,index, &object_type));
    BMOCK_EXPECT_RETURN(ret_status,Finish_Object_Retreival(&f_self, index));
    BMOCK_EXPECT_RETURN(ret_status,Data_Retreival_Complete(&f_self));
    
    BMOCK_REPLAY;

    payload.count = 1;
    payload.self = &f_self;

    Ma_Db_Write_Req_Handler(1,&payload);
    MA_DB_Term();
    BMOCK_VERIFY;
}

/* test write get_prop_* fails */
BMOCK_TEST(madb_tester, test_write_get_prop_cb_fails)
{
    DATA_UTIL_STATUS ret_status = DATA_UTIL_STATUS_OK;
    DATA_UTIL_ULONG index = 0;
    DATA_UTIL_OBJECT_TYPE object_type = DATA_UTIL_OBJECT_TYPE_VIDEO;
    MA_DB_STATUS status;
    MA_DB_WRITE_REQ_PAYLOAD payload;
    DATA_UTIL_BOOL bool_data = DATA_UTIL_TRUE;
    DATA_UTIL_ULONG long_data = 0;
    DATA_UTIL_USHORT ushort_data = 0;
    DATA_UTIL_UBYTE byte_data = 0;
    DATA_UTIL_ULONG instance = 0;
    DATA_PROPERTY_ID property_id = DATA_UTIL_PROPERTY_DURATION;
    DATA_STRING_HANDLE string_data;

    set_testcasename("test_write_get_prop_cb_fails");
    status = MA_DB_Init();
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    Ma_Db_Util_Create_Def_SysString((uint8_t*)"default_str", strlen("default_str"), &string_data);

    create_mocks();

    BMOCK_NON_STRICT {
        BMOCK_EXPECT_RETURN(ret_status,Get_Object_Type(&f_self,index, &object_type));
        BMOCK_EXPECT_RETURN(ret_status,Start_Object_Retreival(&f_self,index));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Bool(&f_self,index,instance,DATA_UTIL_PROPERTY_VIEWED,&bool_data));
        BMOCK_EXPECT_RETURN(ret_status,Finish_Object_Retreival(&f_self, index));
        BMOCK_EXPECT_RETURN(DATA_UTIL_STATUS_ERROR,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_DURATION,&long_data)); /* return failed */
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_RES_BITRATE,&long_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_RECORD_STATUS,&long_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_CONTENT_STATUS,&long_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_BOOKING_TYPE,&long_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_BOOKING_SOURCE,&long_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_BASE_BOOKING_TYPE,&long_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Long(&f_self,index,instance,DATA_UTIL_PROPERTY_SERIES_ID,&long_data));
        BMOCK_EXPECT_RETURN(DATA_UTIL_STATUS_ERROR,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_OBJECT_ID,&string_data)); /* return failed */
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_TITLE,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_UDN,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_RATING,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_RES,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_RES_PROTOCOL_INFO,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_EXT_EVENT_DESCR,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_EXT_EVENT_INFO,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_GENRE,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_ALBUM_ART_URI,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_ACTOR,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_DIRECTOR,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_FRIENDLY_NAME,&string_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_String(&f_self,index,instance,DATA_UTIL_PROPERTY_LOCATOR_EVENT,&string_data));

        /* Expectations below commented as currently no property is of type byte and short */
        /*BMOCK_EXPECT_RETURN(ret_status,Get_Property_Byte(&f_self,index,instance,property_id,&byte_data));
        BMOCK_EXPECT_RETURN(ret_status,Get_Property_Short(&f_self,index,instance,property_id,&ushort_data));*/

        BMOCK_EXPECT_RETURN(ret_status,Data_Retreival_Complete(&f_self));
    }

    BMOCK_REPLAY;

    payload.count = 1;
    payload.self = &f_self;

    Ma_Db_Write_Req_Handler(1,&payload);
    MA_DB_Term();
    BMOCK_VERIFY;
}

/* Get Object list no matching records  */
BMOCK_TEST(madb_tester, test_get_object_no_matching_records)
{
    MA_DB_STATUS status;
    MA_DB_OBJ_LIST_REQUEST_INFO req_info;
    MA_DB_FILTER_PARAMS filter_params;
    MA_DB_ULONG actual_count = 0;
    MA_DB_ULONG total_count = 0;
    MA_DB_ULONG no_of_rows = 5;

    set_testcasename("test_get_object_no_matching_records");

    status = MA_DB_Init();
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    memset(&req_info, 0 , sizeof(req_info));
    req_info.object_type = MA_DB_CDS_VIDEO_ITEM;
    req_info.req_indx = 0;
    req_info.request_count = no_of_rows;
    req_info.num_of_filter_params = 1;
    filter_params.property = MA_DB_PROPERTY_EVENT_REF;
    filter_params.request_value.string.string_type = MA_DB_STRING_TYPE_SYSTEM_STRING;

    req_info.filter_params = &filter_params;

    Ma_Db_Util_Create_Def_SysString((uint8_t*)"default_str", strlen("default_str"),
                                    &(filter_params.request_value.string.string_data.system_string));

    status  = MA_DB_Get_ObjectList(&req_info);

    BOOST_CHECK_EQUAL(status,MA_DB_STATUS_OK);

    status = MA_DB_Get_ObjectCount(req_info.resp_handle, &actual_count, &total_count);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);
    BOOST_CHECK_EQUAL(actual_count, 0);
    BOOST_CHECK_EQUAL(total_count, 0);

    status = MA_DB_Destroy_Response(req_info.resp_handle);
    BOOST_CHECK_EQUAL(status, MA_DB_STATUS_OK);

    MA_DB_Term();    
}


