// MA_DB_TESTER.cpp : Defines the entry point for the console application.
//

//#define BOOST_TEST_MODULE SQLTester
#include "stdafx.h"


#include "sql_stream_obj.h"

struct sql_stream_tester
{
    sql_stream_tester()
    {
        memset(test_case_name, 0 ,sizeof(test_case_name));
        memset(&sql_object, 0 , sizeof(sql_object));
        memset(buff, 0 , sizeof(buff));
        sql_stream_status = SQL_STREAM_OBJ_STATUS_FAILED;
        ptr = NULL;

    }

    ~sql_stream_tester()
    {
        printf("Exiting testcase %s \n\n",test_case_name);
    }

    void set_testcasename(char *testcasename)
    {
        strncpy(test_case_name, testcasename, sizeof(test_case_name));
        printf("\n test case name = %s\n", test_case_name);
    }
    char test_case_name[100];
    SQL_STREAM_OBJ sql_object;
    SQL_STREAM_OBJ_STATUS sql_stream_status;
    char buff[100];
    char *ptr;
};

BMOCK_TEST(sql_stream_tester, test_sql_stream_create_success)
{        
    set_testcasename("test_sql_stream_create_success");

    //sql_stream_status = SQL_Stream_Obj_Create((void *)buff, sizeof(buff), &sql_object);
    BOOST_CHECK_EQUAL(sql_stream_status,SQL_STREAM_OBJ_STATUS_OK);
}

BMOCK_TEST(sql_stream_tester, test_sql_stream_get_buffer_success)
{   
    set_testcasename("test_sql_stream_get_buffer_success");

    //sql_stream_status = SQL_Stream_Obj_Create((void *)buff, sizeof(buff), &sql_object);
    BOOST_CHECK_EQUAL(sql_stream_status,SQL_STREAM_OBJ_STATUS_OK);

   //ptr = (char *)SQL_Stream_Obj_Get_Buffer(&sql_object);
    BOOST_CHECK_EQUAL(ptr,buff);
}

BMOCK_TEST(sql_stream_tester, test_create_table_clause_success)
{	
    set_testcasename("test_create_table_clause_success");

    char *exp_str = " CREATE TABLE IF NOT EXISTS  TEST";

    //sql_stream_status = SQL_Stream_Obj_Create((void *)buff, sizeof(buff), &sql_object);
    BOOST_CHECK_EQUAL(sql_stream_status,SQL_STREAM_OBJ_STATUS_OK);

    //sql_stream_status = SQL_Stream_AppendCreatTableClause(&sql_object, "TEST");
    BOOST_CHECK_EQUAL(sql_stream_status,SQL_STREAM_OBJ_STATUS_OK);

    //ptr = (char *)SQL_Stream_Obj_Get_Buffer(&sql_object);
    
    BOOST_CHECK_EQUAL(0, strcmp(exp_str, ptr));
}

BMOCK_TEST(sql_stream_tester, test_insert_or_replace_clause_success)
{	
    set_testcasename("test_insert_or_replace_clause_success");

    char *exp_str = " INSERT OR REPLACE INTO  TEST";

    //sql_stream_status = SQL_Stream_Obj_Create((void *)buff, sizeof(buff), &sql_object);
    BOOST_CHECK_EQUAL(sql_stream_status,SQL_STREAM_OBJ_STATUS_OK);

    //sql_stream_status = SQL_Stream_AppendInsOrReplaceClause(&sql_object, "TEST");
    BOOST_CHECK_EQUAL(sql_stream_status,SQL_STREAM_OBJ_STATUS_OK);

    //ptr = (char *)SQL_Stream_Obj_Get_Buffer(&sql_object);
    
    BOOST_CHECK_EQUAL(0, strcmp(exp_str, ptr));
}