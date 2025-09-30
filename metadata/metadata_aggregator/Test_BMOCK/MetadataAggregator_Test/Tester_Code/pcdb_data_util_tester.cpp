

#include "stdafx.h"
#include <bmock/bmock.hpp>


#include "pcdbif.h"
#include "aggregator_pcdb_data_util.h"


using namespace bmock;
using namespace std;

extern "C" DATA_UTIL_STATUS Convert_Util_Prop_To_PCDB_Prop(DATA_PROPERTY_ID data_util_prop_id,
                                              PCDB_PROP *pcdb_prop_id);

struct pcdb_data_util_init_tester:public PCDB_DATA_RESPONSE
{
    
    static const int test_result_ok = 0;
    static const int test_result_not_ok = 1;
    pcdb_data_util_init_tester()
    {
        init_pcdb_data_util(this);
        load_pcdb_data_util_with_handlers(this);
    }
};

    /* ;
    START_OBJECT_RETRIEVAL ;
    GET_PROPERTY_NUM_INSTANCE ;
    GET_PROPERTY_BYTE ;
    GET_PROPERTY_SHORT ;
    GET_PROPERTY_LONG ; 
    GET_PROPERTY_STRING ;
    DATA_RETRIEVAL_COMPLETE ;*/

BMOCK_TEST(pcdb_data_util_init_tester, test_NotEqual)
{
#if 0
    BOOST_CHECK_EQUAL(get_obj_type, (GET_OBJECT_TYPE *)NULL);
    BOOST_CHECK_EQUAL(start_retrieval_at_index, NULL);
    BOOST_CHECK_EQUAL(get_property_byte, NULL);
    BOOST_CHECK_EQUAL(get_number_of_instance_of_property, NULL);
    BOOST_CHECK_EQUAL(get_property_short, NULL);
    BOOST_CHECK_EQUAL(get_property_long, NULL);
    BOOST_CHECK_EQUAL(get_property_string, NULL);
    BOOST_CHECK_EQUAL(data_retrieval_complete, NULL);
#endif
};

struct pcdb_data_convertor_tester
{
    
    PCDB_PROP pcdb_property_id; 
    DATA_PROPERTY_ID data_util_property;
    pcdb_data_convertor_tester()
    {
        data_util_property = 	(DATA_PROPERTY_ID)30;

    }
};



struct pcdb_data_util_tester
{
    PCDB_DATA_RESPONSE pcdb_data_response;
    pcdb_data_util_tester()
    {	
        init_pcdb_data_util(&pcdb_data_response);
        load_pcdb_data_util_with_handlers(&pcdb_data_response);
    }
};


struct pcdb_data_util_function_testers
{
    PCDB_DATA_RESPONSE pcdb_data_response;
    XPROGRAM_ID program_ids[20];
    XSTATUS ret_status;
    PCDB_PROP prop_num;
    DATA_UTIL_ULONG index_to_retrieve;
    DATA_UTIL_ULONG instance_to_retrieve;
    DATA_PROPERTY_ID property_id;

    pcdb_data_util_function_testers()
    {
        init_pcdb_data_util(&pcdb_data_response);
        load_pcdb_data_util_with_handlers(&pcdb_data_response);		

        property_id = (DATA_PROPERTY_ID)30;
        instance_to_retrieve = 0;
        index_to_retrieve = 5;
        pcdb_data_response.num_of_search_results = 10;
        ret_status = XSTATUS_OK;	
        Convert_Util_Prop_To_PCDB_Prop(property_id, &prop_num);
        pcdb_data_response.program_id = 100;		
    }
    
    void createRequiredMocks(void)
    {
        BMOCK_CREATE_MOCK("unsigned short PCDB_GetPropBool(const unsigned long,unsigned long,enum _PCDB_PROP,enum xbool *)");
        BMOCK_CREATE_MOCK("unsigned short PCDB_GetPropChar(const unsigned long,unsigned long,enum _PCDB_PROP,unsigned char *)");
        BMOCK_CREATE_MOCK("unsigned short PCDB_GetPropLong(const unsigned long,unsigned long,enum _PCDB_PROP,unsigned long *)");
        BMOCK_CREATE_MOCK("unsigned short PCDB_GetPropShort(const unsigned long,unsigned long,enum _PCDB_PROP,unsigned short *)");
        BMOCK_CREATE_MOCK("unsigned short PCDB_GetPropString(const unsigned long,unsigned long,enum _PCDB_PROP,struct PCDB_STRING_DATA_ *)");
    }
    
};

BMOCK_TEST(pcdb_data_util_function_testers,invoke_boolean_success)
{
    
    XBOOL pVal = XTRUE;
    DATA_UTIL_BOOL bool_data;
    
    createRequiredMocks();
    pcdb_data_response.session_handle = 50;
    BMOCK_EXPECT_RETURN(ret_status,PCDB_GetPropBool(pcdb_data_response.session_handle,pcdb_data_response.program_id, prop_num,&pVal));
    
    BMOCK_REPLAY;  	
    pcdb_data_response.response_handlers.get_property_bool(&pcdb_data_response.response_handlers,
                                                            index_to_retrieve,
                                                            instance_to_retrieve,property_id,&bool_data);

    BMOCK_VERIFY;
}

BMOCK_TEST(pcdb_data_util_function_testers,invoke_boolean_failure)
{
    XBOOL pVal = XTRUE;	
    MAG_STATUS mag_ret_status;	
    DATA_UTIL_BOOL bool_data;
    
    createRequiredMocks();
    ret_status = XSTATUS_ERROR;

    BMOCK_EXPECT_RETURN(ret_status,PCDB_GetPropBool(pcdb_data_response.session_handle,pcdb_data_response.program_id, prop_num,&pVal));
    
    BMOCK_REPLAY;  	
    mag_ret_status = pcdb_data_response.response_handlers.get_property_bool(&pcdb_data_response.response_handlers,
                                                            index_to_retrieve,
                                                            instance_to_retrieve,property_id,&bool_data);

    BOOST_CHECK_NE(MAG_STATUS_OK, mag_ret_status);
    BMOCK_VERIFY;
}


BMOCK_TEST(pcdb_data_util_function_testers,invoke_boolean_invalid_index)
{
    MAG_STATUS mag_ret_status;
    XBOOL pVal = XTRUE;
    //data util function call arguments
    DATA_UTIL_ULONG index_to_retrieve = 50;
    DATA_UTIL_ULONG instance_to_retrieve = 0;
    DATA_PROPERTY_ID property_id = (DATA_PROPERTY_ID)30;
    DATA_UTIL_BOOL bool_data;
    //data util function call arguments end


    mag_ret_status = pcdb_data_response.response_handlers.get_property_bool(&pcdb_data_response.response_handlers,
                                                            index_to_retrieve,
                                                            instance_to_retrieve,property_id,&bool_data);

    BOOST_CHECK_NE(MAG_STATUS_OK, mag_ret_status);

}

//invoke character related functions..
BMOCK_TEST(pcdb_data_util_function_testers,invoke_character_success)
{
    
    XUCHAR pVal = 0;
     DATA_UTIL_UBYTE  byte_data;
    
    createRequiredMocks();
    

    BMOCK_EXPECT_RETURN(ret_status,PCDB_GetPropChar(pcdb_data_response.session_handle,pcdb_data_response.program_id, prop_num,&pVal));
    
    BMOCK_REPLAY;  	
    pcdb_data_response.response_handlers.get_property_byte(&pcdb_data_response.response_handlers,
                                                            index_to_retrieve,
                                                            instance_to_retrieve,property_id,&byte_data);
    BOOST_CHECK_EQUAL(byte_data, pVal);
    BMOCK_VERIFY;
}

BMOCK_TEST(pcdb_data_util_function_testers,invoke_character_invalid_index)
{
    MAG_STATUS mag_ret_status;	
    DATA_UTIL_UBYTE  byte_data;

    index_to_retrieve = 50;

    mag_ret_status = pcdb_data_response.response_handlers.get_property_byte(&pcdb_data_response.response_handlers,
                                                            index_to_retrieve,
                                                            instance_to_retrieve,property_id,&byte_data);

    BOOST_CHECK_NE(MAG_STATUS_OK, mag_ret_status);

}

BMOCK_TEST(pcdb_data_util_function_testers,invoke_character_with_failure)
{
    XUCHAR pVal = 0;
    MAG_STATUS mag_ret_status;	
    DATA_UTIL_UBYTE  byte_data;
    
    createRequiredMocks();
    ret_status = XSTATUS_ERROR;

    //BMOCK_EXPECT_RETURN(ret_status,PCDB_GetPropBool(pcdb_data_response.session_handle,pcdb_data_response.program_id, prop_num,&pVal));
    BMOCK_EXPECT_RETURN(ret_status,PCDB_GetPropChar(pcdb_data_response.session_handle,pcdb_data_response.program_id, prop_num,&pVal));
    BMOCK_REPLAY;  	
    mag_ret_status = pcdb_data_response.response_handlers.get_property_byte(&pcdb_data_response.response_handlers,
                                                            index_to_retrieve,
                                                            instance_to_retrieve,property_id,&byte_data);
    BOOST_CHECK_NE(MAG_STATUS_OK, mag_ret_status);
    BMOCK_VERIFY;
}


//end of char related tests.

//long related functions
BMOCK_TEST(pcdb_data_util_function_testers,invoke_long_success)
{
    
    XULONG pVal = 50;
     DATA_UTIL_ULONG  long_data;
    
    createRequiredMocks();
    

    BMOCK_EXPECT_RETURN(ret_status,PCDB_GetPropLong(pcdb_data_response.session_handle,pcdb_data_response.program_id, prop_num,&pVal));
    
    BMOCK_REPLAY;  	
    pcdb_data_response.response_handlers.get_property_long(&pcdb_data_response.response_handlers,
                                                            index_to_retrieve,
                                                            instance_to_retrieve,property_id,&long_data);
    BOOST_CHECK_EQUAL(long_data, pVal);
    BMOCK_VERIFY;
}



BMOCK_TEST(pcdb_data_util_function_testers,invoke_long_with_failure)
{
    XULONG pVal = 0;
    MAG_STATUS mag_ret_status;	
    DATA_UTIL_ULONG  long_data;
    
    createRequiredMocks();
    ret_status = XSTATUS_ERROR;
    
    BMOCK_EXPECT_RETURN(ret_status,PCDB_GetPropLong(pcdb_data_response.session_handle,pcdb_data_response.program_id, prop_num,&pVal));
    BMOCK_REPLAY;  	
    mag_ret_status = pcdb_data_response.response_handlers.get_property_long(&pcdb_data_response.response_handlers,
                                                                            index_to_retrieve,
                                                                            instance_to_retrieve,property_id,&long_data);
    BOOST_CHECK_NE(MAG_STATUS_OK, mag_ret_status);
    BMOCK_VERIFY;
}

BMOCK_TEST(pcdb_data_util_function_testers,invoke_long_invalid_index)
{
    XULONG pVal = 50;
    DATA_UTIL_ULONG  long_data;

    MAG_STATUS mag_ret_status;	


    index_to_retrieve = 50;

    mag_ret_status = pcdb_data_response.response_handlers.get_property_long(&pcdb_data_response.response_handlers,
                                                            index_to_retrieve,
                                                            instance_to_retrieve,property_id,&long_data);

    BOOST_CHECK_NE(MAG_STATUS_OK, mag_ret_status);

}

//endof long testing

//short related testing functions
BMOCK_TEST(pcdb_data_util_function_testers,invoke_short_success)
{	
    XUSHORT pVal = 50;
     DATA_UTIL_USHORT  short_data;
    
    createRequiredMocks();
    

    BMOCK_EXPECT_RETURN(ret_status,PCDB_GetPropShort(pcdb_data_response.session_handle,pcdb_data_response.program_id, prop_num,&pVal));
    
    BMOCK_REPLAY;  	
    pcdb_data_response.response_handlers.get_property_short(&pcdb_data_response.response_handlers,
                                                            index_to_retrieve,
                                                            instance_to_retrieve,property_id,&short_data);
    BOOST_CHECK_EQUAL(short_data, pVal);
    BMOCK_VERIFY;
}



BMOCK_TEST(pcdb_data_util_function_testers,invoke_short_with_failure)
{
    XUSHORT pVal = 50;
    DATA_UTIL_USHORT  short_data;
    MAG_STATUS mag_ret_status;
    
    createRequiredMocks();
    ret_status = XSTATUS_ERROR;
    
    BMOCK_EXPECT_RETURN(ret_status,PCDB_GetPropShort(pcdb_data_response.session_handle,pcdb_data_response.program_id, prop_num,&pVal));

    BMOCK_REPLAY;  	
    mag_ret_status = pcdb_data_response.response_handlers.get_property_short(&pcdb_data_response.response_handlers,
                                                                            index_to_retrieve,
                                                                            instance_to_retrieve,property_id,&short_data);
    BOOST_CHECK_NE(MAG_STATUS_OK, mag_ret_status);
    BMOCK_VERIFY;
}

BMOCK_TEST(pcdb_data_util_function_testers,invoke_short_invalid_index)
{

    DATA_UTIL_USHORT  short_data;
    MAG_STATUS mag_ret_status;

    index_to_retrieve = 50;

    mag_ret_status = pcdb_data_response.response_handlers.get_property_short(&pcdb_data_response.response_handlers,
                                                            index_to_retrieve,
                                                            instance_to_retrieve,property_id,&short_data);

    BOOST_CHECK_NE(MAG_STATUS_OK, mag_ret_status);

}

//endof short testing

//string related testing functions.

BMOCK_TEST(pcdb_data_util_function_testers,invoke_string_success)
{	
    PCDB_STRING_DATA pVal;
     DATA_STRING_HANDLE  string_data;
    MAG_STATUS mag_ret_status;
    createRequiredMocks();

    pVal.string_type = PCDB_STRING_TYPE_SYSTEM_STRING;
    pVal.string.system_string = (PCDB_SYSTEM_STRING)50;

    BMOCK_EXPECT_RETURN(ret_status,PCDB_GetPropString(pcdb_data_response.session_handle,pcdb_data_response.program_id, prop_num,&pVal));
    
    BMOCK_REPLAY;  	
    BOOST_CHECK_NO_THROW( mag_ret_status = pcdb_data_response.response_handlers.get_property_string(&pcdb_data_response.response_handlers,index_to_retrieve,instance_to_retrieve,property_id,&string_data));

    //srini fix me
//    BOOST_CHECK_EQUAL(string_data, pVal.string.system_string); //ask asher
    BMOCK_VERIFY;
}



BMOCK_TEST(pcdb_data_util_function_testers,invoke_string_with_failure)
{
    PCDB_STRING_DATA pVal;
     DATA_STRING_HANDLE  string_data;
    MAG_STATUS mag_ret_status;
    createRequiredMocks();

    pVal.string_type = PCDB_STRING_TYPE_SYSTEM_STRING;
    pVal.string.system_string = (PCDB_SYSTEM_STRING)50;
    ret_status = XSTATUS_ERROR;
    BMOCK_EXPECT_RETURN(ret_status,PCDB_GetPropString(pcdb_data_response.session_handle,pcdb_data_response.program_id, prop_num,&pVal));
    
    BMOCK_REPLAY;  	
    BOOST_CHECK_NO_THROW( mag_ret_status = pcdb_data_response.response_handlers.get_property_string(&pcdb_data_response.response_handlers,index_to_retrieve,instance_to_retrieve,property_id,&string_data));
        
    BOOST_CHECK_NE(MAG_STATUS_OK, mag_ret_status);
    BMOCK_VERIFY;
}

BMOCK_TEST(pcdb_data_util_function_testers,invoke_string_invalid_index)
{
    DATA_STRING_HANDLE  string_data;
    MAG_STATUS mag_ret_status;

    index_to_retrieve = 50;

    BOOST_CHECK_NO_THROW( mag_ret_status = pcdb_data_response.response_handlers.get_property_string(&pcdb_data_response.response_handlers,index_to_retrieve,instance_to_retrieve,property_id,&string_data));

    BOOST_CHECK_NE(MAG_STATUS_OK, mag_ret_status);

}

//end of string related testing




//object retrieval related testcases

struct start_object_retrieval_tester
{
    PCDB_DATA_RESPONSE pcdb_data_response;
    XSTATUS ret_status;
    XULONG retrivel_index;
    XULONG pNum_elems;
    PCDB_CALLBACK_TYPE callback_type;
    DATA_UTIL_STATUS data_util_ret_status;
    start_object_retrieval_tester()
    {
        callback_type = PCDB_CALLBACK_TYPE_CLIENT_CONTEX;
        pNum_elems = 1;
        retrivel_index = 5;
        ret_status = XSTATUS_OK;
        init_pcdb_data_util(&pcdb_data_response);
        load_pcdb_data_util_with_handlers(&pcdb_data_response);
        pcdb_data_response.num_of_search_results  =10;
    }

    void createRequiredMocks(void)
    {
        BMOCK_CREATE_MOCK("unsigned short PCDB_GetResultProgramIds(const unsigned long,unsigned long,unsigned long *,unsigned long *,enum PCDB_CALLBACK_TYPE)");
        BMOCK_CREATE_MOCK("unsigned short PCDB_StartRetriveResultForProgId(const unsigned long,const unsigned long,enum PCDB_CALLBACK_TYPE)");
    }
};


BMOCK_TEST(start_object_retrieval_tester,call_function_basic_test)
{
    XULONG number_of_program_ids = 1;

    createRequiredMocks();
    
    BMOCK_EXPECT_RETURN(ret_status,PCDB_GetResultProgramIds(pcdb_data_response.session_handle,retrivel_index, &number_of_program_ids,&pcdb_data_response.program_id, callback_type));
    
    BMOCK_EXPECT_RETURN(ret_status,PCDB_StartRetriveResultForProgId(pcdb_data_response.session_handle,pcdb_data_response.program_id, callback_type));
    
    BMOCK_REPLAY;  	
    data_util_ret_status = pcdb_data_response.response_handlers.start_retrieval_at_index(&pcdb_data_response.response_handlers,retrivel_index);
    BMOCK_VERIFY;
}	

BMOCK_TEST(start_object_retrieval_tester,retrieval_index_with_form_factor_check)
{
    createRequiredMocks();
    XULONG number_of_program_ids = 1;
    pcdb_data_response.retrieval_offset = 1;
    pcdb_data_response.retrieval_factor = 10;
    retrivel_index = 5;
    MAG_ULONG expected_retrieval_index = 15;

    BMOCK_EXPECT_RETURN(ret_status,PCDB_GetResultProgramIds(pcdb_data_response.session_handle,expected_retrieval_index, &number_of_program_ids,&pcdb_data_response.program_id, callback_type));
    
    BMOCK_EXPECT_RETURN(ret_status,PCDB_StartRetriveResultForProgId(pcdb_data_response.session_handle,pcdb_data_response.program_id, callback_type));
    
    BMOCK_REPLAY;  	
    data_util_ret_status = pcdb_data_response.response_handlers.start_retrieval_at_index(&pcdb_data_response.response_handlers,retrivel_index);
    BMOCK_VERIFY;
}

struct finish_object_retrieval_tester
{
    PCDB_DATA_RESPONSE pcdb_data_response;
    XSTATUS ret_status;
    XULONG retrivel_index;
    XULONG pNum_elems;
    PCDB_CALLBACK_TYPE callback_type;
    DATA_UTIL_STATUS data_util_ret_status;
    finish_object_retrieval_tester()
    {

        init_pcdb_data_util(&pcdb_data_response);
        load_pcdb_data_util_with_handlers(&pcdb_data_response);

        callback_type = PCDB_CALLBACK_TYPE_CLIENT_CONTEX;
        pNum_elems = 1;
        retrivel_index = 5;
        ret_status = XSTATUS_OK;
    }

    void createRequiredMocks(void)
    {
        BMOCK_CREATE_MOCK("unsigned short PCDB_StopRetriveResultForProgId(const unsigned long,const unsigned long,enum PCDB_CALLBACK_TYPE)");
    }
};


BMOCK_TEST(finish_object_retrieval_tester,call_function_basic_test)
{
    createRequiredMocks();
    
    retrivel_index = 0;
    BMOCK_EXPECT_RETURN(ret_status,PCDB_StopRetriveResultForProgId(pcdb_data_response.session_handle,pcdb_data_response.program_id, callback_type));
    
    BMOCK_REPLAY;  	
    data_util_ret_status = pcdb_data_response.response_handlers.finish_data_retrieval(&pcdb_data_response.response_handlers,retrivel_index);
    BMOCK_VERIFY;
}

BMOCK_TEST(finish_object_retrieval_tester,call_function_pcdb_return_error)
{
    createRequiredMocks();
    ret_status = XSTATUS_ERROR;
    retrivel_index = 0;
    BMOCK_EXPECT_RETURN(ret_status,PCDB_StopRetriveResultForProgId(pcdb_data_response.session_handle,pcdb_data_response.program_id, callback_type));
    
    BMOCK_REPLAY;  	
    data_util_ret_status = pcdb_data_response.response_handlers.finish_data_retrieval(&pcdb_data_response.response_handlers,retrivel_index);
    BOOST_CHECK_NE(MAG_STATUS_OK, data_util_ret_status);
    BMOCK_VERIFY;
}