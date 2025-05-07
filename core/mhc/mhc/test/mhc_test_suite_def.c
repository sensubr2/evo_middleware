
/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* system includes */
#include "semaphore.h"

/* MHC includes */
#include "apimhc.h"
#include "mhc_test_internal.h"

CU_ErrorCode CUNIT_MHC_Suite1()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_client[] = {
        { "1- Creating one client", Test_MHC_Client_create },
        { "2- Creating max. allowed clients", Test_MHC_Max_Client_Create },
        { "3- Creating client with same info", Test_MHC_Same_Client },
        { "4- Creating client with invalid handle", Test_MHC_Client_Invalid_Handle },
        { "5- Creating client with invalid App Name", Test_Invalid_Appname },
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite1[] = {
        { "1- MHC_API_CLIENT_CreateClient", suite_dummy_init_func, suite_dummy_cleanup_func, test_client },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite1);
    suite_num = 1;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;

}

CU_ErrorCode CUNIT_MHC_Suite2()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_AssignListener[] = {
           { "1- Assigning a listener", Test_MHC_Assign_Newlistener },
           { "2- Removing a listener", Test_MHC_Unassign_Listener },
           { "3- Assigning a listener with Invalid handle ", Test_MHC_Invalid_Handle },
           CU_TEST_INFO_NULL,
        };

        CU_SuiteInfo suite2[] = {
           { "2- MHC_API_CLIENT_AssignListener", suitecommon_init_func,suitecommon_cleanup_func,test_AssignListener},
           CU_SUITE_INFO_NULL,
        };
        error = CU_register_suites(suite2);


    suite_num = 2;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);

    MHC_Set_Result_Format(cunit_suite_no);
    return error;

}

CU_ErrorCode CUNIT_MHC_Suite3()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_GetAppInfo[] = {
         { "1- Calling with valid params", Test_MHC_Get_App_Info },
         { "2- Calling with invalid handle", Test_MHC_Get_App_Invalid_Handle },
         { "3- Calling with invalid App Information", Test_MHC_Invalid_App_info },
         CU_TEST_INFO_NULL,
      };

      CU_SuiteInfo suite3[] = {
         { "3- MHC_API_CLIENT_GetApplicationInformation", suite3_init_func,suite3_cleanup_func,test_GetAppInfo},
         CU_SUITE_INFO_NULL,
      };
    error = CU_register_suites(suite3);

    suite_num = 3;

    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);

    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MHC_Suite4()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_DestroyClient[] = {
      { "1- Calling with valid params", Test_MHC_Destroy_Client },
      { "2- Calling with invalid handle", Test_MHC_Destroy_Invalid_Handle },
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite4[] = {
      { "4- MHC_API_CLIENT_DestroyClient", suite4_init_func,suite4_cleanup_func,test_DestroyClient},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite4);
    suite_num = 4;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MHC_Suite5()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_SessionCreate[] = {
      { "1- Create and delete one session with valid params", Test_MHC_Session_Create },
      { "2- Create multiple session with same AppID/PID/MC", Test_MHC_Session_Max_Create },
      { "3- Create a session with invalid session handle", Test_MHC_Session_Invalid_Handle },
      { "4- Create a session with invalid MC", Test_MHC_Session_Invalid_MediaConn },
      { "5- Create a session with invalud client handle", Test_MHC_Session_Invalid_Client_Handle },
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite5[] = {
     { "5- MHC_API_SESSION_CreateSession", suite5_init_func,suite5_cleanup_func,test_SessionCreate},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite5);
    suite_num = 5;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite6()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_Session_Connection[] = {
      { "1- Calling with valid params", Test_MHC_Session_AssignConn },
      { "2- Assign invalid MC to session", Test_MHC_Session_Assign_Invalid_MediaConn },
      { "3- Assign MC to invalid session", Test_MHC_Session_Assign_Invalid_Session },
      { "4- Resume session with MC not available and assign media connection", Test_MHC_Session_Resume_Session_McNotAvailable},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite6[] = {
     { "6- MHC_API_SESSION_AssignConnection", suite6_init_func,suite6_cleanup_func,test_Session_Connection},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite6);
    suite_num = 6;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite7()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_SessionSuspend[] = {
      { "1- Calling with valid params", Test_MHC_Session_SuspendSession },
      { "2- Calling with invalid session handle", Test_MHC_Session_Suspend_Invalid_Handle },
      { "3- Suspend an already suspended session", Test_MHC_Session_ReSuspend},
      { "4- Suspend resumed session", Test_MHC_Session_Suspend_resumed_Session},
      { "5- suspend a deleted session", Test_MHC_Session_Suspend_Destroyed_Session },
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite7[] = {
     { "7- MHC_API_SESSION_SuspendSession", suite7_init_func,suite7_cleanup_func,test_SessionSuspend},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite7);
    suite_num = 7;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite8()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_SessionResume[] = {
      { "1- Resume a session with valid params", Test_MHC_Session_ResumeSession },
      { "2- Resume an invalid session", Test_MHC_Session_Resume_Invalid_Handle },
      { "3- Resume a session before suspend", Test_MHC_Session_Resume_Before_Suspend },
      { "4- Resume the same session twice", Test_MHC_Session_Resume_twice_On_Same_Session },
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite8[] = {
     { "8- MHC_API_SESSION_ResumeSession", suite8_init_func,suite8_cleanup_func,test_SessionResume},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite8);
    suite_num = 8;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MHC_Suite9()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_SessionDestroy[] = {
      { "1- Destroy a valid session", Test_MHC_Session_DestroySession },
      { "2- Destroy an invalid session", Test_MHC_Session_Destroy_Invalid_Handle },
      { "3- Destroy same session twice", Test_MHC_Session_Destroy_Twice },
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite9[] = {
     { "9- MHC_API_SESSION_DestroySession", suite9_init_func,suite9_cleanup_func,test_SessionDestroy},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite9);
    suite_num = 9;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MHC_Suite10()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_ModuleOpen[] = {
      { "1- Open a module (by name) with RAM storage", Test_MHC_Module_Request_RAM_Storage },
      { "2- Open a module (by name) with BFS storage", Test_MHC_Module_Request_BFS_Storage },
      { "3- Open module with invalid handle", Test_MHC_Module_Session_Invalid_Handle },
      { "4- Open module with NULL module info", Test_MHC_Module_Null_Info },
      { "5- Open module with invalid info", Test_MHC_Module_Invalid_Info },
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite10[] = {
     { "10- MHC_API_ACNM_OpenModuleByName", suite10_init_func,suite10_cleanup_func,test_ModuleOpen},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite10);
    suite_num = 10;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite11()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_ModuleClose[] = {
      { "1- Close module with valid params", Test_MHC_Module_Close},
      { "2- Close module with invalid handle", Test_MHC_Module_Close_Invalid_Handle},
      { "3- Close a module twice", Test_MHC_Module_Close_Twices},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite11[] = {
     { "11- MHC_API_MODULE_CloseModule", suite11_init_func,suite11_cleanup_func,test_ModuleClose},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite11);
    suite_num = 11;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite12()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_ModuleDelete[] = {
      { "1- Delete a module with valid params", Test_MHC_Module_Delete},
      { "2- Delete a module with invalid handle", Test_MHC_Module_Delete_Invalid_Handle},
      { "3- Delete a module twice", Test_MHC_Module_Delete_Twices},
      { "4- Delete a module of storage type BFS", Test_MHC_Module_Delete_BFS_Module},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite12[] = {
     { "12- MHC_API_MODULE_DeleteModule", suite12_init_func,suite12_cleanup_func,test_ModuleDelete},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite12);
    suite_num = 12;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite13()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_ModuleMonitor[] = {
      { "1- Enable monitoring of a valid module", Test_MHC_Module_Monitor_Enable},
      { "2- Enable monitoring with invalid handle", Test_MHC_Module_Monitor_Invalid_Handle},
      { "3- Enable monitoring with invalid filepath", Test_MHC_Module_Monitor_Invalid_Filepath},
      { "4- Enable monitoring twice", Test_MHC_Module_Monitor_Twice},
      { "5- Disable monitoring of valid module", Test_MHC_Module_Monitor_Disable},
      { "6- Disable monitoring for module where it wasn't enabled", Test_MHC_Module_Monitor_Disable_Without_Monitor},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite13[] = {
     { "13- MHC_API_MODULE_MonitorModule", suite13_init_func,suite13_cleanup_func,test_ModuleMonitor},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite13);
    suite_num = 13;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite14()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_ModuleGetCount[] = {
      { "1- Get no of SC for a valid session", Test_MHC_Module_Get_Count},
      { "2- Calling API for session with invalid handle", Test_MHC_Module_Invalid_Handle_Get_Count},
      { "3- Calling API with invalid SC type", Test_MHC_Module_Invalid_SCtype_Get_Count},
      { "4- calling API with SC_count as NULL pointer", Test_MHC_Module_Invalid_Get_Count},
      { "5- Calling API where SC-type not found", Test_MHC_Module_Get_Count_SCtype},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite14[] = {
     { "14- MHC_API_SC_GetCount - [Get count of given Sub-Container type]", suite14_init_func,suite14_cleanup_func,test_ModuleGetCount},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite14);
    suite_num = 14;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MHC_Suite15()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_ModuleGetInfo[] = {
      { "1- Call API with valid params", Test_MHC_Module_Get_Info},
      { "2- Get SC info and count of that type", Test_MHC_Module_Get_Info_Count},
      { "3- Get SC info with invalid session handle", Test_MHC_Module_Invalid_Handle_Get_Info},
      { "4- Get SC info with invalid SC type", Test_MHC_Module_Invalid_SCtype_Get_Info},
      { "5- Get SC info with NULL storage buffer", Test_MHC_Module_Invalid_SCinfo_Buffer},
      { "6- Get SC info with NULL total_count", Test_MHC_Module_Invalid_total_count},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite15[] = {
     { "15- MHC_API_SC_GetInfo - [Get sub-container info]", suite15_init_func,suite15_cleanup_func,test_ModuleGetInfo},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite15);
    suite_num = 15;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite16()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_ModuleGetInfobyID[] = {
      { "1- Get raw SC data by valid SC id", Test_MHC_Module_GetData_by_Id},
      { "2- Calling API with invalid session handle", Test_MHC_Module_GetData_by_Id_Invalid_Handle},
      { "3- Calling API with NULL SC storage buffer", Test_MHC_Module_GetData_by_Id_Invalid_Buffer},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite16[] = {
     { "16- MHC_API_SC_GetDataById - [Get SC raw data by SC_ID]",
       suite16_init_func,
       suite16_cleanup_func,
       test_ModuleGetInfobyID},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite16);
    suite_num = 16;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite17()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_ModuleGetInfoByType[] = {
      { "1- Get raw SC data by valid SC type", Test_MHC_Module_GetData_by_Type},
      { "2- Calling API with invalid session handle", Test_MHC_Module_GetData_by_Type_Invalid_Handle},
      { "3- Calling API with NULL SC storage buffer", Test_MHC_Module_GetData_by_Type_Invalid_Buffer},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite17[] = {
     { "17- MHC_API_SC_GetDataByType - [Get SC raw data by SC type]",
       suite17_init_func,
       suite17_cleanup_func,
       test_ModuleGetInfoByType},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite17);
    suite_num = 17;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite18()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_ModuleGetInfoByIndex[] = {
      { "1- Get one module info for valid params", Test_MHC_Module_Info_By_Index},
      { "2- Get all module info for valid params in loop", Test_MHC_Module_Info_By_Start_Index},
      { "3- Get module info for invalid session handle", Test_MHC_Module_Info_By_Index_Invalid_Handle},
      { "4- Get module info for invalid info storage buffer", Test_MHC_Module_Info_By_Index_Invalid_Buffer},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite18[] = {
     { "18- MHC_API_ACNM_GetModuleInfoByIndex [from named module App List SC]",
       suite18_init_func,
       suite18_cleanup_func,
       test_ModuleGetInfoByIndex},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite18);
    suite_num = 18;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite19()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_ModuleOpenByName[] = {
      { "1- Open module by name", Test_MHC_Module_Info_By_Name},
      { "2- Open (named) module with invalid session handle", Test_MHC_Module_Info_By_Name_Invalid_Handle},
      { "3- Open (named) module with invalid BFS storage path", Test_MHC_Module_Info_By_Name_Invalid_Storage_Path},
      { "4- Open (named) module with invalid storage type", Test_MHC_Module_Info_By_Name_Invalid_Storage_Type},
      { "5- Open (named) module with invalid module name", Test_MHC_Module_Info_By_Name_Invalid_Module_Name},
      { "6- Open (named) module SFM timeout expected", Test_MHC_Module_Info_By_Name_ModuleTimeout},
      { "7- Open (named) module (1 valid section sent) SFM timeout expected", Test_MHC_Module_Info_By_Name_ModuleTimeoutAfterFirstSection},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite19[] = {
     { "19- MHC_API_ACNM_OpenModuleByName [AC module]",
       suite19_init_func,
       suite19_cleanup_func,
       test_ModuleOpenByName},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite19);
    suite_num = 19;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MHC_Suite20()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_Session_AC_Scenario[] = {
      { "1- Open named module(AC) which is already acquired", Test_MHC_Session_AC_Scenario},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite20[] = {
     { "20- Session and its AC Acquisition scenario", suite20_init_func,suite20_cleanup_func,test_Session_AC_Scenario},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite20);
    suite_num = 20;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MHC_Suite21()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_Module_AC_Scenario[] = {
      { "1- Open named module(AC) which is already acquired", Test_MHC_Module_AC_Scenario},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite21[] = {
     { "21- Session and its AC Acquisition scenario", suite21_init_func,suite21_cleanup_func,test_Module_AC_Scenario},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite21);
    suite_num = 21;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MHC_Suite22()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_Module_Scenario[] = {
      { "1- Open named AC module", Test_MHC_Module_Scenario},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite22[] = {
     { "22- Open AC module Scenario", suite22_init_func,suite22_cleanup_func,test_Module_Scenario},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite22);
    suite_num = 22;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite23()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_Module_Open_Scenario[] = {
      { "1- Open named AC module", Test_MHC_Open_Module_Scenario},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite23[] = {
     { "23- Open AC module Scenario", suite23_init_func,suite23_cleanup_func,test_Module_Open_Scenario},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite23);
    suite_num = 23;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MHC_Suite24()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_Module_Suspend_Scenario[] = {
      { "1- Open named AC module", Test_MHC_Suspend_Scenario},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite24[] = {
     { "24- Open AC module Scenario", suite24_init_func,suite24_cleanup_func,test_Module_Suspend_Scenario},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite24);
    suite_num = 24;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MHC_Suite25()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_Module_Resume_Scenario[] = {
      { "1- Open AC > Suspend Session > Assign MC > Resume Sessions", Test_MHC_Resume_Scenario},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite25[] = {
     { "25- Session suspend/resume scenarios",
       suite25_init_func,
       suite25_cleanup_func,
       test_Module_Resume_Scenario},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite25);
    suite_num = 25;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MHC_Suite26()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_Module_Monitor_Scenario[] = {
        { "1- Set monitor AC > new AC notified > new module notified", Test_MHC_Monitor_Scenario},
        { "2- Set monitor AC once > new AC notified > new module notified", Test_MHC_MonitorOnce_Scenario},
        { "3- Set monitor AC > new AC notified > new module notified > reset monitor", Test_MHC_MonitorEnableDisable_Scenario},
        { "4- Set monitor AC > session suspend/resume > new AC notified > new module notified", Test_MHC_MonitorEnableWithMcChange_Scenario},
        { "5- Set monitor AC once > reset monitor", Test_MHC_MonitorOnce_OnceDisable},
        { "6- Set monitor AC > delete module > set monitor once ", Test_Monitor_OnceAgianWithInvalidModule},
        { "7- Set monitor AC > new AC notified > new module notified > Open module", Test_Monitor_OnceOpenData},
        { "8- Set monitor AC > session suspend/resume > new AC notified > new module notified", Test_MHC_MonitorOnceWithMcChange_Scenario},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite26[] = {
     { "26- AC and normal module monitoring scenarios", suite26_init_func,suite26_cleanup_func,test_Module_Monitor_Scenario},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite26);
    suite_num = 26;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite27()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_Session_Cancel_Scenario[] = {
      { "1- Open module > enable monitoring > destroy session and client", Test_MHC_Session_Cancel_Scenario},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite27[] = {
     { "27-Session and client destroy scenarios", suite27_init_func,suite27_cleanup_func,test_Session_Cancel_Scenario},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite27);
    suite_num = 27;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite28()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_Session_SC_Info_Scenario[] = {
      { "1. Get SC count > Get SC Info > Get SC data by id > Get SC data by type", Test_MHC_Session_SC_Info_Scenario},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite28[] = {
     { "28- [MHC_API_SC/ACBR/ACNM_Get_xxx()] AC SC access scenarios",
       suite28_init_func,
       suite28_cleanup_func,
       test_Session_SC_Info_Scenario},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite28);
    suite_num = 28;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MHC_Suite29()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_Session_Suspend_Resume[] = {
        { "1- Open module > suspend session > reopen same module > Set MC > resume session > delete module", Test_MHC_Module_Suspend_OpenModule_Resume_Scenario},
        { "2- Open multiple modules on session resume", Test_MHC_Module_Suspend_OpenMultipleModule_Resume_Scenario},
        { "3- Open module > suspend session > delete module > resume session", Test_MHC_Module_Suspend_Close_Delete_Resume_Scenario},
        { "4- Open module > suspend session > enable monitoring > resume session >  new AC notified > new module notified", Test_MHC_Module_Suspend_Monitor_Resume_Scenario},
        { "5- Open module > suspend session > enable monitoring> disable monitoring > resume session > new module notified", Test_MHC_Module_Suspend_Enable_Disable_Resume_Scenario},
        { "6- Open module > suspend session > delete and re-open module > resume session ", Test_MHC_Module_Suspend_Delete_Open_Resume_Scenario},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite29[] = {
     { "29- Sessions scenarios", suite29_init_func,suite29_cleanup_func,test_Session_Suspend_Resume},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite29);
    suite_num = 29;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite30()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_Trigger_Check[] = {
        { "1- PMT for new MC and new service", Test_MHC_Trigger_01_01},
        { "2- PMT for existing MC and new service", Test_MHC_Trigger_01_02},
        { "3- PMT for exiting MC and existing service", Test_MHC_Trigger_01_03},
        { "4- PMT for new MC and existing service (on other MC, rare case)", Test_MHC_Trigger_01_04},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite30[] = {
     { "30- PMT notification scenarios without ROOT data", suite30_init_func,suite30_cleanup_func,test_Trigger_Check},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite30);
    suite_num = 30;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite31()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_Trigger_Check[] = {
        { "1- PMT for new MC and new service", Test_MHC_Trigger_02_01},
        { "2- PMT for existing MC, existing service and same ROOT PID", Test_MHC_Trigger_02_02},
        { "3- PMT for existing MC, existing service and new ROOT PID", Test_MHC_Trigger_02_03},
        { "4- PMT for exiting MC and new service", Test_MHC_Trigger_02_04},
        { "5- PMT for new MC and existing service (on other MC, rare case)", Test_MHC_Trigger_02_05},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite31[] = {
     { "31 - PMT notification scenarios with single ROOT data", suite31_init_func,suite31_cleanup_func,test_Trigger_Check},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite31);
    suite_num = 31;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite32()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_Trigger_Check[] = {
        { "1- PMT for new MC, new service and new ROOT PID list", Test_MHC_Trigger_03_01},
        { "2- PMT for existing MC, new service and new ROOT PID list", Test_MHC_Trigger_03_02},
        { "3- PMT for existing MC, existing service and all ROOT PIDs are same", Test_MHC_Trigger_03_03},
        { "4- PMT for existing MC, existing service and some of ROOT PIDs removed", Test_MHC_Trigger_03_04},
        { "5- PMT for existing MC, existing service and new ROOT PIDs added", Test_MHC_Trigger_03_05},
        { "6- PMT for new MC and existing service (on other MC, rare case)", Test_MHC_Trigger_03_06},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite32[] = {
     { "32- PMT notification scenarios with multiple ROOT data", suite32_init_func,suite32_cleanup_func,test_Trigger_Check},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite32);
    suite_num = 32;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite33()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_Trigger_Check[] = {
        { "1- Media connection running", Test_MHC_Trigger_04_01},
        { "2- Media connection destroyed / lost", Test_MHC_Trigger_04_02},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite33[] = {
     { "33- MC notification scenarios with one MC, one service one root", suite33_init_func,suite33_cleanup_func,test_Trigger_Check},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite33);
    suite_num = 33;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite34()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_Trigger_Check[] = {
        { "1- Create a new client, send pmt and root", Test_MHC_Trigger_20_01},
        { "2- Create a new client with multiple apps in root", Test_MHC_Trigger_20_02},
        { "3- Create multiple clients and check for app found notification", Test_MHC_Trigger_20_03},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite34[] = {
     { "34- PMT/ROOT trigger scenarios", suite34_init_func,suite34_cleanup_func,test_Trigger_Check},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite34);
    suite_num = 34;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite35()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_Trigger_Check[] = {
        { "1", Test_MHC_Module_AcqRAM_30_01},
        { "2", Test_MHC_Module_AcqRAM_30_02},
        { "3", Test_MHC_Module_AcqRAM_30_03},
        { "4", Test_MHC_Module_AcqRAM_30_04},
        { "5", Test_MHC_Module_AcqRAM_30_05},
        { "6", Test_MHC_Module_AcqRAM_30_06},
        { "7", Test_MHC_Module_AcqRAM_30_07},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite35[] = {
     { "35", suite35_init_func,suite35_cleanup_func,test_Trigger_Check},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite35);
    suite_num = 35;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite36()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_Trigger_Check[] = {
        { "1", Test_MHC_Module_AcqRAM_31_01},
        { "2", Test_MHC_Module_AcqRAM_31_02},
        { "3", Test_MHC_Module_AcqRAM_31_03},
        { "4", Test_MHC_Module_AcqRAM_31_04},
        { "5", Test_MHC_Module_AcqRAM_31_05},
        { "6", Test_MHC_Module_AcqRAM_31_06},
        { "7", Test_MHC_Module_AcqRAM_31_07},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite36[] = {
     { "36", suite36_init_func,suite36_cleanup_func,test_Trigger_Check},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite36);
    suite_num = 36;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite37()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_Trigger_Check[] = {
        { "1", Test_MHC_Module_AcqRAM_32_01},
        { "2", Test_MHC_Module_AcqRAM_32_02},
        { "3", Test_MHC_Module_AcqRAM_32_03},
        { "4", Test_MHC_Module_AcqRAM_32_04},
        { "5", Test_MHC_Module_AcqRAM_32_05},
        { "6", Test_MHC_Module_AcqRAM_32_06},
        { "7", Test_MHC_Module_AcqRAM_32_07},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite37[] = {
     { "37", suite37_init_func,suite37_cleanup_func,test_Trigger_Check},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite37);
    suite_num = 37;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite38()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_Trigger_Check[] = {
        { "1", Test_MHC_Module_AcqRAM_33_01},
        { "2", Test_MHC_Module_AcqRAM_33_02},
        { "3", Test_MHC_Module_AcqRAM_33_03},
        { "4", Test_MHC_Module_AcqRAM_33_04},
        { "5", Test_MHC_Module_AcqRAM_33_05},
        { "6", Test_MHC_Module_AcqRAM_33_06},
        { "7", Test_MHC_Module_AcqRAM_33_07},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite38[] = {
     { "38", suite38_init_func,suite38_cleanup_func,test_Trigger_Check},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite38);
    suite_num = 38;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite39()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_Trigger_Check[] = {
        { "1", Test_MHC_Module_AcqRAM_34_01},
        { "2", Test_MHC_Module_AcqRAM_34_02},
        { "3", Test_MHC_Module_AcqRAM_34_03},
        { "4", Test_MHC_Module_AcqRAM_34_04},
        { "5", Test_MHC_Module_AcqRAM_34_05},
        { "6", Test_MHC_Module_AcqRAM_34_06},
        { "7", Test_MHC_Module_AcqRAM_34_07},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite39[] = {
     { "39", suite39_init_func,suite39_cleanup_func,test_Trigger_Check},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite39);
    suite_num = 39;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite40()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_Trigger_Check[] = {
        { "1", Test_MHC_Module_AcqRAM_35_01},
        { "2", Test_MHC_Module_AcqRAM_35_02},
        { "3", Test_MHC_Module_AcqRAM_35_03},
        { "4", Test_MHC_Module_AcqRAM_35_04},
        { "5", Test_MHC_Module_AcqRAM_35_05},
        { "6", Test_MHC_Module_AcqRAM_35_06},
        { "7", Test_MHC_Module_AcqRAM_35_07},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite40[] = {
     { "40", suite40_init_func,suite40_cleanup_func,test_Trigger_Check},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite40);
    suite_num = 40;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite41()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_Trigger_Check[] = {
        { "1", Test_MHC_Module_AcqRAM_130_01},
        { "2", Test_MHC_Module_AcqRAM_130_02},
        { "3", Test_MHC_Module_AcqRAM_130_03},
        { "4", Test_MHC_Module_AcqRAM_130_04},
        { "5", Test_MHC_Module_AcqRAM_130_05},
        { "6", Test_MHC_Module_AcqRAM_130_06},
        { "7", Test_MHC_Module_AcqRAM_130_07},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite41[] = {
     { "41", suite41_init_func,suite41_cleanup_func,test_Trigger_Check},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite41);
    suite_num = 41;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite42()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_Trigger_Check[] = {
        { "1", Test_MHC_Module_AcqRAM_131_01},
        { "2", Test_MHC_Module_AcqRAM_131_02},
        { "3", Test_MHC_Module_AcqRAM_131_03},
        { "4", Test_MHC_Module_AcqRAM_131_04},
        { "5", Test_MHC_Module_AcqRAM_131_05},
        { "6", Test_MHC_Module_AcqRAM_131_06},
        { "7", Test_MHC_Module_AcqRAM_131_07},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite42[] = {
     { "42", suite42_init_func,suite42_cleanup_func,test_Trigger_Check},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite42);
    suite_num = 42;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite43()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_Trigger_Check[] = {
        { "1", Test_MHC_Module_AcqRAM_132_01},
        { "2", Test_MHC_Module_AcqRAM_132_02},
        { "3", Test_MHC_Module_AcqRAM_132_03},
        { "4", Test_MHC_Module_AcqRAM_132_04},
        { "5", Test_MHC_Module_AcqRAM_132_05},
        { "6", Test_MHC_Module_AcqRAM_132_06},
        { "7", Test_MHC_Module_AcqRAM_132_07},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite43[] = {
     { "43", suite43_init_func,suite43_cleanup_func,test_Trigger_Check},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite43);
    suite_num = 43;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite44()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_Trigger_Check[] = {
        { "1", Test_MHC_Module_AcqRAM_133_01},
        { "2", Test_MHC_Module_AcqRAM_133_02},
        { "3", Test_MHC_Module_AcqRAM_133_03},
        { "4", Test_MHC_Module_AcqRAM_133_04},
        { "5", Test_MHC_Module_AcqRAM_133_05},
        { "6", Test_MHC_Module_AcqRAM_133_06},
        { "7", Test_MHC_Module_AcqRAM_133_07},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite44[] = {
     { "44", suite44_init_func,suite44_cleanup_func,test_Trigger_Check},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite44);
    suite_num = 44;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite45()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_Trigger_Check[] = {
        { "1", Test_MHC_Module_AcqRAM_134_01},
        { "2", Test_MHC_Module_AcqRAM_134_02},
        { "3", Test_MHC_Module_AcqRAM_134_03},
        { "4", Test_MHC_Module_AcqRAM_134_04},
        { "5", Test_MHC_Module_AcqRAM_134_05},
        { "6", Test_MHC_Module_AcqRAM_134_06},
        { "7", Test_MHC_Module_AcqRAM_134_07},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite45[] = {
     { "45", suite45_init_func,suite45_cleanup_func,test_Trigger_Check},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite45);
    suite_num = 45;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite46()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_Trigger_Check[] = {
        { "1", Test_MHC_Module_AcqRAM_135_01},
        { "2", Test_MHC_Module_AcqRAM_135_02},
        { "3", Test_MHC_Module_AcqRAM_135_03},
        { "4", Test_MHC_Module_AcqRAM_135_04},
        { "5", Test_MHC_Module_AcqRAM_135_05},
        { "6", Test_MHC_Module_AcqRAM_135_06},
        { "7", Test_MHC_Module_AcqRAM_135_07},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite46[] = {
     { "46", suite46_init_func,suite46_cleanup_func,test_Trigger_Check},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite46);
    suite_num = 46;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite47()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo Test_MHC_moduleID_Change[] = {
      { "1- New AC with new module version updates", Test_MHC_ModuleID_Change_Scenario},
      { "2- Open a module and enable monitor at same time", Test_MHC_ModuleID_Change_Scenario_With_Monitoring},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite47[] = {
     { "47- Module ID_Change scenarios", suite47_init_func,suite47_cleanup_func,Test_MHC_moduleID_Change},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite47);
    suite_num = 47;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite48()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo Test_MHC_Appl_ID_Appl_PID_change[] = {
      { "1- Client session with invalid App ID and  PID", Test_MHC_Appl_ID_Appl_PID_Change_Scenario},
      { "2- Same ROOT sent on 2 media connections with session created with first MC", Test_MHC_CreateSession_With_SameRoot_From_Diff_Mc},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite48[] = {
     { "48- App_ID_App_PID_change", suite48_init_func,suite48_cleanup_func,Test_MHC_Appl_ID_Appl_PID_change},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite48);
    suite_num = 48;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite49()
{
    CU_ErrorCode   error;
    char                  cunit_suite_no[10];
    USHORT            suite_num;

    CU_TestInfo Test_Suspend_On_Resume[] = {
      { "1- Open three modules > suspend and resume session > suspend again", Test_MHC_Suspend_over_resume},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite49[] = {
     { "49- Suspend over resume", suite49_init_func,suite49_cleanup_func,Test_Suspend_On_Resume},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite49);
    suite_num = 49;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

/* ULive00877918 */
CU_ErrorCode CUNIT_MHC_Suite50()
{
    CU_ErrorCode    error;
    char            cunit_suite_no[15];
    USHORT          suite_num;

    CU_TestInfo test_ModuleMonitorVersion[] = {
      { "01- Enable monitor/acquire mode", Test_MHC_Module_Version_Monitor_Enable},
      { "02- Enable monitor/acquire mode with invalid session handle", Test_MHC_Module_Version_Monitor_Invalid_Handle},
      { "03- Enable monitor/acquire mode with invalid storage file path", Test_MHC_Module_Version_Monitor_Invalid_Filepath},
      { "04- Enable monitor/acquire mode twice", Test_MHC_Module_Version_Monitor_Twice},
      { "05- Enable monitor/acquire mode > new version notified > disable monitoring", Test_MHC_Module_Version_Monitor_Disable},
      { "06- Disable monitor before enabling", Test_MHC_Module_Version_Monitor_Disable_Without_Monitor},
      { "07- Enable AC monitoring > new version in AC notified and new AC notified", Test_MHC_Module_Version_Monitor_Notify},
      { "08- Enable AC monitoring > new version in AC notified and new AC notified > disable monitor_notify", Test_MHC_Module_Version_Monitor_Notify_Disable},
      { "09- Disable monitor_notify before enabling", Test_MHC_Module_Version_Monitor_Notify_Disable_Without_Monitor},
      { "10- Enable monitor_by_AC mode twice", Test_MHC_Module_Version_Monitor_Notify_Twice},
      { "11- Enable monitor/acquire before AC update", Test_MHC_Module_Version_Monitor_Before_AC},
      { "12- Enable monitor/acquire (to handle junk section)", Test_MHC_Module_Version_Monitor_Handle_JunkSections},
      { "13- Enable monitor/acquire (where last section is not coming first)", Test_MHC_Module_Version_Monitor_Last_section_First_false},
      { "14- Enable monitor/acquire (for module having mroe number of sections)", Test_MHC_Module_Version_Monitor_Handle_MoreSections},
      { "15- Enable monitoring_by_AC mode > version updated notified", Test_MHC_Module_Version_Monitor_ByAC},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite50[] = {
     { "50- Module Version Monitor (by AC) scenarios", suite50_init_func,suite50_cleanup_func,test_ModuleMonitorVersion},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite50);
    suite_num = 50;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}


/* ULive00877273 */
CU_ErrorCode CUNIT_MHC_Suite51()
{
    CU_ErrorCode   error;
    char           cunit_suite_no[10];
    USHORT         suite_num;

    CU_TestInfo Test_UncompressedSize[] = {
      { "1- Calling for uncompressed size", Test_MHC_Module_Extra_Module_Info},
      { "2- Calling for uncompressed size with wrong name", Test_MHC_Module_Extra_Module_Info_Wrong_Name},
      { "3- Calling for uncompressed size with invalid handle", Test_MHC_Module_Extra_Module_Info_Non_Compressed},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite51[] = {
     { "51-  MHC_API_ACNM_GetExtraModuleInfoByName", suite51_init_func,suite51_cleanup_func,Test_UncompressedSize},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite51);
    suite_num = 51;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MHC_Suite52(void)
{
    CU_ErrorCode   error;
    char           cunit_suite_no[10];
    USHORT         suite_num;

    CU_TestInfo Test_MHC_Set_Reset_SessionProperty[] = {
      { "1- Setting MC property", Test_MHC_Set_MC_And_Appl_ID_SessionProperty},
      { "2- Set/Reset Session Open Filter property", Test_MHC_Set_Reset_OpenFilter_Flag_SessionProperty},
      { "3- Calling with invalid params/use cases", Test_MHC_SessionProperty_FailureCases},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite52[] = {
     { "52- MHC_API_SESSION_SetProperty() [Set/Reset Session Property]", suite52_init_func,suite52_cleanup_func,Test_MHC_Set_Reset_SessionProperty},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite52);
    suite_num = 52;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite53(void)
{
    CU_ErrorCode   error;
    char           cunit_suite_no[10];
    USHORT         suite_num;

    CU_TestInfo Test_MHC_Software_filtering[] = {
      { "1- Normal Flow (where session created for open filtering)", Test_MHC_Software_filtering_Normal},
      { "2- Set/reset open filter Property for normal session", Test_MHC_Software_filtering_SetProperty},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite53[] = {
     { "53- Software Filtering Scenarios", suite53_init_func,suite53_cleanup_func,Test_MHC_Software_filtering},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite53);
    suite_num = 53;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite54(void)
{
    CU_ErrorCode   error;
    char           cunit_suite_no[10];
    USHORT         suite_num;

    CU_TestInfo Test_Update_Monitoring[] = {
      { "1- AC Acquired First", Test_MHC_Update_Monitoring_AC_Acq_First},
      { "2- Module Acquired First", Test_MHC_Update_Monitoring_Module_Acq_First},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite54[] = {
     { "54- Monitoring scenarios (rasing between AC and module sections)", suite54_init_func,suite54_cleanup_func,Test_Update_Monitoring},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite54);
    suite_num = 54;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite55(void)
{
    CU_ErrorCode   error;
    char           cunit_suite_no[10];
    USHORT         suite_num;

    CU_TestInfo MHC_Module_Update_Mismatch_with_AC[] = {
      { "1- Module Version Mismatch with AC", Test_MHC_Module_Version_Mismatch_with_AC},
      { "2- Update Module Monitoring by AC", Test_MHC_Module_Update_Monitoring_By_AC},
      { "3- Validate module length status", Test_MHC_Module_Validate_Module_Length},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite55[] = {
     { "55-Module Update", suite55_init_func,suite55_cleanup_func,MHC_Module_Update_Mismatch_with_AC},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite55);
    suite_num = 55;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite56(void)
{
    CU_ErrorCode   error;
    char           cunit_suite_no[10];
    USHORT         suite_num;

    CU_TestInfo MHC_ModuleVersionInAC[] = {
      { "1- Read 5bit Module Version", Test_MHC_ModuleVersionInAC},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite56[] = {
     { "56- MHC Module Version In AC", suite56_init_func,suite56_cleanup_func,MHC_ModuleVersionInAC},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite56);
    suite_num = 56;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite57(void)
{
    CU_ErrorCode   error;
    char           cunit_suite_no[10];
    USHORT         suite_num;

    CU_TestInfo MHC_Test_large_Module[] = {
      { "1- Open large module (normal use case)", Test_MHC_Open_Large_Module_Scenario},
      { "2- Open Large module while session suspended", Test_MHC_Open_Large_Module_While_Session_Suspended},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite57[] = {
     { "57- Test large module of > 255 sections", suite57_init_func, suite57_cleanup_func, MHC_Test_large_Module},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite57);
    suite_num = 57;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite58(void)
{
    CU_ErrorCode   error;
    char           cunit_suite_no[10];
    USHORT         suite_num;

    CU_TestInfo MHC_Test_Module_Caching[] = {
      { "1- AC Caching-Open Module during AC update", Test_MHC_AC_Caching},
      { "2- Module Count during AC update", Test_MHC_Module_Count_during_AC_Caching},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite58[] = {
     { "58 - Test Module Caching", suite58_init_func, suite58_cleanup_func, MHC_Test_Module_Caching},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite58);
    suite_num = 58;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

/* CQ 1479466 */
CU_ErrorCode CUNIT_MHC_Suite59(void)
{
    CU_ErrorCode   error;
    char           cunit_suite_no[10];
    USHORT         suite_num;

    CU_TestInfo MHC_Test_Session_types[] = {
      { "1- Resume session after PMT", Test_MHC_Session_Resume_After_PMT},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite59[] = {
     { "59 - Session created with invalid AppId/PID", suite59_init_func, suite59_cleanup_func, MHC_Test_Session_types},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite59);
    suite_num = 59;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

/* CQ 1490332 */
CU_ErrorCode CUNIT_MHC_Suite60(void)
{
    CU_ErrorCode   error;
    char           cunit_suite_no[10];
    USHORT         suite_num;

    CU_TestInfo MHC_Test_version_updates[] = {
      { "1- Module version update found (ahead of AC)", Test_MHC_Module_Update_Before_AC},
      { "2- Module version update found (ahead of AC) with channel zap ", Test_MHC_Module_Update_Before_AC_with_suspend_resume},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite60[] = {
     { "60 - module and AC version update scenarios", suite60_init_func, suite60_cleanup_func, MHC_Test_version_updates},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite60);
    suite_num = 60;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

/* CQ 1500396 */
CU_ErrorCode CUNIT_MHC_Suite61(void)
{
    CU_ErrorCode   error;
    char           cunit_suite_no[10];
    USHORT         suite_num;

    CU_TestInfo MHC_Test_multiple_SFM_Session[] = {
      { "1 - Creating more SFM session than allowed mediaconnection", Test_MHC_Running_Multiple_Sessions},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite61[] = {
     { "61 - Multiple SFM session scenarios",
            suite61_init_func,
            suite61_cleanup_func,
            MHC_Test_multiple_SFM_Session},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite61);
    suite_num = 61;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

/* CQ 1506083 */
CU_ErrorCode CUNIT_MHC_Suite62(void)
{
    CU_ErrorCode   error;
    char           cunit_suite_no[10];
    USHORT         suite_num;

    CU_TestInfo MHC_Test_root_open_scenario[] = {
      { "1 - Open ROOT module where same section version repeated", Test_MHC_Module_Open_Root_Module_With_Same_Section_Repeated},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite62[] = {
     { "62 - ROOT module Acquisition scenarios",
            suite62_init_func,
            suite62_cleanup_func,
            MHC_Test_root_open_scenario},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite62);
    suite_num = 62;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

/* CQ 1743565 */
CU_ErrorCode CUNIT_MHC_Suite63(void)
{
    CU_ErrorCode   error;
    char           cunit_suite_no[10];
    USHORT         suite_num;

    CU_TestInfo MHC_Test_AC_corruption[] = {
      { "1 - Upon handling Version update for a module to which module id changed", Test_MHC_Session_AC_Verion_Update_Scenario},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite63[] = {
     { "63 - Check App container availability",
            suite63_init_func,
            suite63_cleanup_func,
            MHC_Test_AC_corruption},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite63);
    suite_num = 63;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MHC_Suite64(void)
{
    CU_ErrorCode   error;
    char           cunit_suite_no[10];
    USHORT         suite_num;

    CU_TestInfo MHC_Test_Module_download_status[] = {
      { "1 - Check with invalid Module Handle", Test_MHC_MODULE_GetDownloadProgressInfo_With_Invalid_Module_Handle},
      { "2 - Check with invalid Progress Info", Test_MHC_MODULE_GetDownloadProgressInfo_With_Invalid_Progress_Info},
      { "3 - While a Module is in downloading state Get the number of downloaded sections and total sections", Test_MHC_MODULE_GetDownloadProgressInfo_Scenario},
      CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite64[] = {
     { "64 - Get the number of sections downloaded for a module which is in downloading state",
            suite64_init_func,
            suite64_cleanup_func,
            MHC_Test_Module_download_status},
      CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite64);
    suite_num = 64;
    CUNIT_MHC_SUITE_REGISTER(cunit_suite_no,suite_num);
    MHC_Set_Result_Format(cunit_suite_no);
    return error;
}



