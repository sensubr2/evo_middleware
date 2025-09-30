#include "stdafx.h"

#include "aggregator_upnp_data_util.h"

extern "C" DATA_UTIL_STATUS Convert_Util_Prop_To_Nav_Prop(DATA_PROPERTY_ID data_util_prop_id,
											   NAVT_REQ_PROPERTY_TYPE *nav_prop_id);

struct upnp_data_util_tester
{
	UPNP_DATA_RESPONSE upnp_data_response;
	DATA_UTIL_ULONG index_to_retrieve;
	DATA_UTIL_ULONG instance_to_retrieve;
	DATA_PROPERTY_ID property_id;
	NAVT_REQ_PROPERTY_TYPE prop_num;
 
    NAVT_STATUS ret_status;
	NAVT_REQ_PROPERTY_DATA_TYPE  resp_data_type;
	NAVT_UINT32 num_of_data;
    NAVT_REQUESTED_DATA_TYPES data;

	upnp_data_util_tester()
    {
        ret_status = NAVT_STATUS_OK;
		prop_num = (NAVT_REQ_PROPERTY_TYPE)30;	
		init_upnp_data_util(&upnp_data_response);
		load_upnp_data_util_with_handlers(&upnp_data_response);

        upnp_data_response.num_of_items = 10;

		property_id = (DATA_PROPERTY_ID)30;
		instance_to_retrieve = 0;
		index_to_retrieve = 5;
	}
    void createRequiredMocks(void)
    {
        BMOCK_CREATE_MOCK("enum _navt_status NAVTOOLS_API_GetParameter_AtIndex(unsigned long,unsigned long,unsigned int,enum _navt_req_property_type_,enum _navt_req_property_data_type_,union _navt_requested_data_types_ *)");
    }
};
struct finish_upnp_object_retrieval_tester
{
    NAVT_REQ_PROPERTY_TYPE prop_num;
    UPNP_DATA_RESPONSE upnp_data_response;
	NAVT_STATUS ret_status;
	DATA_UTIL_STATUS data_util_ret_status;
	finish_upnp_object_retrieval_tester()
	{
		ret_status = NAVT_STATUS_OK;
		prop_num = (NAVT_REQ_PROPERTY_TYPE)30;	
		init_upnp_data_util(&upnp_data_response);
		load_upnp_data_util_with_handlers(&upnp_data_response);

        upnp_data_response.num_of_items = 10;		

	}
    void createRequiredMocks(void)
    {
        BMOCK_CREATE_MOCK("enum _navt_status NAVTOOLS_API_DestroyRespHandle(unsigned long)");
    }
};


BMOCK_TEST(upnp_data_util_tester,invoke_boolean_success)
{

	DATA_UTIL_BOOL bool_data;
	DATA_UTIL_STATUS status;
	resp_data_type = DATATYPE_BOOL;
	num_of_data = 1;
	upnp_data_response.nav_tool_resp_handle = 50;
	instance_to_retrieve = num_of_data;

	status = Convert_Util_Prop_To_Nav_Prop(property_id, &prop_num);
	BOOST_CHECK_EQUAL(status,DATA_UTIL_STATUS_OK);

    createRequiredMocks();
    BMOCK_EXPECT_RETURN(ret_status,NAVTOOLS_API_GetParameter_AtIndex(upnp_data_response.nav_tool_resp_handle,index_to_retrieve,num_of_data,prop_num,resp_data_type,&data));

	BMOCK_REPLAY;  	
	upnp_data_response.response_handlers.get_property_bool(&upnp_data_response.response_handlers,
															index_to_retrieve,
															instance_to_retrieve,property_id,&bool_data);

	BMOCK_VERIFY;
}

BMOCK_TEST(upnp_data_util_tester,invoke_boolean_failure)
{

	DATA_UTIL_BOOL bool_data;
    DATA_UTIL_STATUS data_util_ret_status = DATA_UTIL_STATUS_ERROR;

	resp_data_type = DATATYPE_BOOL;
	num_of_data = 1;
	upnp_data_response.nav_tool_resp_handle = 50;
	instance_to_retrieve = num_of_data;

    ret_status = NAVT_STATUS_NOT_OK;
	
	data_util_ret_status = Convert_Util_Prop_To_Nav_Prop(property_id, &prop_num);
	BOOST_CHECK_EQUAL(data_util_ret_status,DATA_UTIL_STATUS_OK);
    
	createRequiredMocks();

    BMOCK_EXPECT_RETURN(ret_status,NAVTOOLS_API_GetParameter_AtIndex(upnp_data_response.nav_tool_resp_handle,index_to_retrieve,num_of_data,prop_num,resp_data_type,&data));

	BMOCK_REPLAY;  	
	data_util_ret_status = upnp_data_response.response_handlers.get_property_bool(&upnp_data_response.response_handlers,
															index_to_retrieve,								
                                                            instance_to_retrieve,
                                                            property_id,
                                                            &bool_data);

    BOOST_CHECK_NE(data_util_ret_status,DATA_UTIL_STATUS_OK);

	BMOCK_VERIFY;
}

BMOCK_TEST(upnp_data_util_tester,invoke_boolean_invalid_index)
{
	MAG_STATUS mag_ret_status;
	DATA_UTIL_ULONG index_to_retrieve = 50;
	DATA_UTIL_ULONG instance_to_retrieve = 0;
	DATA_PROPERTY_ID property_id = (DATA_PROPERTY_ID)30;
	DATA_UTIL_BOOL bool_data;

	mag_ret_status = upnp_data_response.response_handlers.get_property_bool(&upnp_data_response.response_handlers,
															index_to_retrieve,
															instance_to_retrieve,property_id,&bool_data);

	BOOST_CHECK_NE(MAG_STATUS_OK, mag_ret_status);

}

//character related test cases.
BMOCK_TEST(upnp_data_util_tester,invoke_character_success)
{
	DATA_UTIL_UBYTE  byte_data;
	resp_data_type = DATATYE_CHAR;
	DATA_UTIL_STATUS data_util_ret_status = DATA_UTIL_STATUS_ERROR;

	num_of_data = 1;
	upnp_data_response.nav_tool_resp_handle = 50;
	instance_to_retrieve = num_of_data;

	data_util_ret_status = Convert_Util_Prop_To_Nav_Prop(property_id, &prop_num);
	BOOST_CHECK_EQUAL(data_util_ret_status,DATA_UTIL_STATUS_OK);
    
	createRequiredMocks();
    BMOCK_EXPECT_RETURN(ret_status,NAVTOOLS_API_GetParameter_AtIndex(upnp_data_response.nav_tool_resp_handle,index_to_retrieve,num_of_data,prop_num,resp_data_type,&data));

	BMOCK_REPLAY;  	
	upnp_data_response.response_handlers.get_property_byte(&upnp_data_response.response_handlers,
															index_to_retrieve,
															instance_to_retrieve,property_id,&byte_data);
    
	BMOCK_VERIFY;
}

BMOCK_TEST(upnp_data_util_tester,invoke_character_invalid_index)
{
	MAG_STATUS mag_ret_status;	
	DATA_UTIL_UBYTE  byte_data;

	index_to_retrieve = 50;

	mag_ret_status = upnp_data_response.response_handlers.get_property_byte(&upnp_data_response.response_handlers,
															index_to_retrieve,
															instance_to_retrieve,property_id,&byte_data);

	BOOST_CHECK_NE(MAG_STATUS_OK, mag_ret_status);

}

BMOCK_TEST(upnp_data_util_tester,invoke_character_with_failure)
{
	MAG_STATUS mag_ret_status;	
	DATA_UTIL_UBYTE  byte_data;
	DATA_UTIL_STATUS data_util_ret_status = DATA_UTIL_STATUS_ERROR;
    createRequiredMocks();
	ret_status = NAVT_STATUS_NOT_OK;

    resp_data_type = DATATYE_CHAR;
	num_of_data = 1;
	upnp_data_response.nav_tool_resp_handle = 50;
	instance_to_retrieve = num_of_data;
	
	data_util_ret_status = Convert_Util_Prop_To_Nav_Prop(property_id, &prop_num);
	BOOST_CHECK_EQUAL(data_util_ret_status,DATA_UTIL_STATUS_OK);

	//BMOCK_EXPECT_RETURN(ret_status,PCDB_GetPropBool(pcdb_data_response.session_handle,pcdb_data_response.program_ids[5], prop_num,&pVal));
	BMOCK_EXPECT_RETURN(ret_status,NAVTOOLS_API_GetParameter_AtIndex(upnp_data_response.nav_tool_resp_handle,index_to_retrieve,num_of_data,prop_num,resp_data_type,&data));
	BMOCK_REPLAY;  	
	mag_ret_status = upnp_data_response.response_handlers.get_property_byte(&upnp_data_response.response_handlers,
															index_to_retrieve,
															instance_to_retrieve,property_id,&byte_data);
    BOOST_CHECK_NE(MAG_STATUS_OK, mag_ret_status);
	BMOCK_VERIFY;
}

//end of char related tests.

//long related functions
BMOCK_TEST(upnp_data_util_tester,invoke_long_success)
{
	MAG_STATUS mag_ret_status;	
	 DATA_UTIL_ULONG  long_data;
	 DATA_UTIL_STATUS data_util_ret_status = DATA_UTIL_STATUS_ERROR;

	resp_data_type = DATATYPE_ULONG;
	num_of_data = 1;
	upnp_data_response.nav_tool_resp_handle = 50;
	instance_to_retrieve = num_of_data;

	createRequiredMocks();
	
	
	data_util_ret_status = Convert_Util_Prop_To_Nav_Prop(property_id, &prop_num);
	BOOST_CHECK_EQUAL(data_util_ret_status,DATA_UTIL_STATUS_OK);

	BMOCK_EXPECT_RETURN(ret_status,NAVTOOLS_API_GetParameter_AtIndex(upnp_data_response.nav_tool_resp_handle,index_to_retrieve,num_of_data,prop_num,resp_data_type,&data));
	
	BMOCK_REPLAY;  	
	upnp_data_response.response_handlers.get_property_long(&upnp_data_response.response_handlers,
															index_to_retrieve,
															instance_to_retrieve,property_id,&long_data);
    
	BMOCK_VERIFY;
}



BMOCK_TEST(upnp_data_util_tester,invoke_long_with_failure)
{
	MAG_STATUS mag_ret_status;	
	DATA_UTIL_ULONG  long_data;
	DATA_UTIL_STATUS data_util_ret_status = DATA_UTIL_STATUS_ERROR;

    createRequiredMocks();
	ret_status = NAVT_STATUS_NOT_OK;
	
	 resp_data_type = DATATYPE_ULONG;
	num_of_data = 1;
	upnp_data_response.nav_tool_resp_handle = 50;
	instance_to_retrieve = num_of_data;

	data_util_ret_status = Convert_Util_Prop_To_Nav_Prop(property_id, &prop_num);
	BOOST_CHECK_EQUAL(data_util_ret_status,DATA_UTIL_STATUS_OK);

	BMOCK_EXPECT_RETURN(ret_status,NAVTOOLS_API_GetParameter_AtIndex(upnp_data_response.nav_tool_resp_handle,index_to_retrieve,num_of_data,prop_num,resp_data_type,&data));
	BMOCK_REPLAY;  	
	mag_ret_status = upnp_data_response.response_handlers.get_property_long(&upnp_data_response.response_handlers,
															index_to_retrieve,
															instance_to_retrieve,property_id,&long_data);
    BOOST_CHECK_NE(MAG_STATUS_OK, mag_ret_status);
	BMOCK_VERIFY;
    
}


BMOCK_TEST(upnp_data_util_tester,invoke_long_invalid_index)
{

	DATA_UTIL_ULONG  long_data;

	MAG_STATUS mag_ret_status;	


	index_to_retrieve = 50;

	mag_ret_status = upnp_data_response.response_handlers.get_property_long(&upnp_data_response.response_handlers,
															index_to_retrieve,
															instance_to_retrieve,property_id,&long_data);

	BOOST_CHECK_NE(MAG_STATUS_OK, mag_ret_status);

}

//endof long testing

BMOCK_TEST(upnp_data_util_tester,invoke_short_success)
{	
	DATA_UTIL_USHORT  short_data = 0;
	DATA_UTIL_STATUS data_util_ret_status = DATA_UTIL_STATUS_ERROR;

	createRequiredMocks();	

    resp_data_type = DATATYPE_ULONG;
	num_of_data = 1;
	upnp_data_response.nav_tool_resp_handle = 50;
	instance_to_retrieve = num_of_data;
	
	data_util_ret_status = Convert_Util_Prop_To_Nav_Prop(property_id, &prop_num);
	BOOST_CHECK_EQUAL(data_util_ret_status,DATA_UTIL_STATUS_OK);

	BMOCK_EXPECT_RETURN(ret_status,NAVTOOLS_API_GetParameter_AtIndex(upnp_data_response.nav_tool_resp_handle,index_to_retrieve,num_of_data,prop_num,resp_data_type,&data));
    	
	
	BMOCK_REPLAY;  	
	upnp_data_response.response_handlers.get_property_short(&upnp_data_response.response_handlers,
															index_to_retrieve,
															instance_to_retrieve,property_id,&short_data); 

	BMOCK_VERIFY;
}



BMOCK_TEST(upnp_data_util_tester,invoke_short_with_failure)
{
	MAG_STATUS mag_ret_status;	
	DATA_UTIL_USHORT  short_data;
	DATA_UTIL_STATUS data_util_ret_status = DATA_UTIL_STATUS_ERROR;

    createRequiredMocks();

	ret_status = NAVT_STATUS_NOT_OK;
	
	resp_data_type = DATATYPE_ULONG;
	num_of_data = 1;
	upnp_data_response.nav_tool_resp_handle = 50;
	instance_to_retrieve = num_of_data;

	data_util_ret_status = Convert_Util_Prop_To_Nav_Prop(property_id, &prop_num);
	BOOST_CHECK_EQUAL(data_util_ret_status,DATA_UTIL_STATUS_OK);

	BMOCK_EXPECT_RETURN(ret_status,NAVTOOLS_API_GetParameter_AtIndex(upnp_data_response.nav_tool_resp_handle,index_to_retrieve,num_of_data,prop_num,resp_data_type,&data));

	BMOCK_REPLAY;  	
	mag_ret_status = upnp_data_response.response_handlers.get_property_short(&upnp_data_response.response_handlers,
																			index_to_retrieve,
																			instance_to_retrieve,property_id,&short_data);
    BOOST_CHECK_NE(MAG_STATUS_OK, mag_ret_status);
	BMOCK_VERIFY;
}


BMOCK_TEST(upnp_data_util_tester,invoke_short_invalid_index)
{
	DATA_UTIL_USHORT  short_data;
	MAG_STATUS mag_ret_status;

	index_to_retrieve = 50;

	mag_ret_status = upnp_data_response.response_handlers.get_property_short(&upnp_data_response.response_handlers,
															index_to_retrieve,
															instance_to_retrieve,property_id,&short_data);

	BOOST_CHECK_NE(MAG_STATUS_OK, mag_ret_status);

}
//end of short related testing.

//string related testing functions.

BMOCK_TEST(upnp_data_util_tester,invoke_string_success)
{	
    MAG_STATUS mag_ret_status;
    DATA_STRING_HANDLE  string_data;
	DATA_UTIL_STATUS data_util_ret_status = DATA_UTIL_STATUS_ERROR;

    resp_data_type = DATATYPE_SYSTEM_STRING;
	num_of_data = 1;
	upnp_data_response.nav_tool_resp_handle = 50;
	instance_to_retrieve = num_of_data;
    createRequiredMocks();

	data_util_ret_status = Convert_Util_Prop_To_Nav_Prop(property_id, &prop_num);
	BOOST_CHECK_EQUAL(data_util_ret_status,DATA_UTIL_STATUS_OK);
	
	BMOCK_EXPECT_RETURN(ret_status,NAVTOOLS_API_GetParameter_AtIndex(upnp_data_response.nav_tool_resp_handle,index_to_retrieve,num_of_data,prop_num,resp_data_type,&data));
    	

	BMOCK_REPLAY;  	
	BOOST_CHECK_NO_THROW(mag_ret_status = upnp_data_response.response_handlers.get_property_string(&upnp_data_response.response_handlers,index_to_retrieve,instance_to_retrieve,property_id,&string_data));

	//srini fix me
//    BOOST_CHECK_EQUAL(string_data, pVal.string.system_string); //ask asher
	BMOCK_VERIFY;
}

BMOCK_TEST(upnp_data_util_tester,invoke_string_with_failure)
{
	MAG_STATUS mag_ret_status;
    DATA_STRING_HANDLE  string_data;
    resp_data_type = DATATYPE_SYSTEM_STRING;
	DATA_UTIL_STATUS data_util_ret_status = DATA_UTIL_STATUS_ERROR;

	num_of_data = 1;
	upnp_data_response.nav_tool_resp_handle = 50;
	instance_to_retrieve = num_of_data;
    ret_status = NAVT_STATUS_NOT_OK;
    createRequiredMocks();
	
	data_util_ret_status = Convert_Util_Prop_To_Nav_Prop(property_id, &prop_num);
	BOOST_CHECK_EQUAL(data_util_ret_status,DATA_UTIL_STATUS_OK);
	
	BMOCK_EXPECT_RETURN(ret_status,NAVTOOLS_API_GetParameter_AtIndex(upnp_data_response.nav_tool_resp_handle,index_to_retrieve,num_of_data,prop_num,resp_data_type,&data));
    	

	BMOCK_REPLAY;  	
	BOOST_CHECK_NO_THROW(mag_ret_status = upnp_data_response.response_handlers.get_property_string(&upnp_data_response.response_handlers,index_to_retrieve,instance_to_retrieve,property_id,&string_data));

	//srini fix me
//    BOOST_CHECK_EQUAL(string_data, pVal.string.system_string); //ask asher
	BMOCK_VERIFY;
}

BMOCK_TEST(upnp_data_util_tester,invoke_string_invalid_index)
{
	DATA_STRING_HANDLE  string_data;
	MAG_STATUS mag_ret_status;

	index_to_retrieve = 50;

	BOOST_CHECK_NO_THROW( mag_ret_status = upnp_data_response.response_handlers.get_property_string(&upnp_data_response.response_handlers,index_to_retrieve,instance_to_retrieve,property_id,&string_data));

	BOOST_CHECK_NE(MAG_STATUS_OK, mag_ret_status);

}

//end of string related testing
//

 NAVT_STATUS NAVTOOLS_API_DestroyRespHandle
                         (NAVT_IN         NAVT_ULONG  resp_handle);

BMOCK_TEST(finish_upnp_object_retrieval_tester,call_function_basic_test)
{
	createRequiredMocks();
	
	DATA_UTIL_ULONG retrivel_index = 0;

    BMOCK_EXPECT_RETURN(ret_status,NAVTOOLS_API_DestroyRespHandle(upnp_data_response.nav_tool_resp_handle));
    
	BMOCK_REPLAY;  	
	data_util_ret_status = upnp_data_response.response_handlers.data_retrieval_complete(&upnp_data_response.response_handlers);
	BMOCK_VERIFY;
}


BMOCK_TEST(finish_upnp_object_retrieval_tester,call_function_pcdb_return_error)
{
    createRequiredMocks();
	
	DATA_UTIL_ULONG retrivel_index = 0;
    ret_status = NAVT_STATUS_NOT_OK;
    BMOCK_EXPECT_RETURN(ret_status,NAVTOOLS_API_DestroyRespHandle(upnp_data_response.nav_tool_resp_handle));
    
	BMOCK_REPLAY;  	
	data_util_ret_status = upnp_data_response.response_handlers.data_retrieval_complete(&upnp_data_response.response_handlers);
    BOOST_CHECK_NE(DATA_UTIL_STATUS_OK, data_util_ret_status);
	BMOCK_VERIFY;
}
