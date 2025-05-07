#include "mhc_sdlm_test_internal.h"

#define PAIT_FILE_VERSION_TWO_NUM  (2)

static  UBYTE* readfile(UBYTE* file_name);

CU_TestInfo sdlm_test_suites[] = {
        {"01 - SDLM - SDLM Download package API", Test_01_01_SDLM},
        {"02 - SDLM - SDLM Parse PAIT missing app_Id attribute ", Test_01_02_SDLM},
        {"03 - SDLM - SDLM Parse PAIT software type optional field and ver of PAIT are missing ", Test_01_03_SDLM},
        {"04 - SDLM - SDLM Parse PAIT signalling descriptor is missing", Test_01_04_SDLM},
        {"05 - SDLM - SDLM Parse PAIT and creates vsCVT message", Test_01_05_SDLM},
        {"06 - SDLM - SDLM Application info structure is set to zero", Test_01_06_SDLM},
        {"07 - SDLM - SDLM Application transport protocol field is set to HTTP but expected field is MHC", Test_01_07_SDLM},
        {"08 - SDLM - SDLM Client Register UnRegister Test", Test_01_08_SDLM},
        {"09 - SDLM - SDLM Multiple Client Register Test", Test_01_09_SDLM},
        {"10 - SDLM - SDLM Module Download Test", Test_01_10_SDLM},
        {"11 - SDLM - SDLM Module Download With invalid module name", Test_01_11_SDLM},
        {"12 - SDLM - SDLM Stop Download module with valid params", Test_01_12_SDLM},
        {"13 - SDLM - SDLM Stop Download With invalid module name", Test_01_13_SDLM},
        {"14 - SDLM - SDLM Download status of the module", Test_01_14_SDLM},
        {"15 - SDLM - SDLM Download status for invalid module", Test_01_15_SDLM},
        {"16 - SDLM - SDLM PAIT Version Changed monitoring", Test_01_16_SDLM},
        {"17 - SDLM - SDLM GetFirmwareVersion", Test_01_17_SDLM},
        {"18 - SDLM - SDLM GetDownloadPercent of valid module", Test_01_18_SDLM},
        {"19 - SDLM - SDLM GetDownloadPercent of invalid module", Test_01_19_SDLM},
        {"20 - SDLM - SDLM GetPaitStatus ", Test_01_20_SDLM},
        {"21 - SDLM - SDLM Verify Signature with valid crx file", Test_01_21_SDLM},
        {"22 - SDLM - SDLM Verify Signature with invalid crx file", Test_01_22_SDLM},
        {"23 - SDLM - SDLM Valid X509 certificate", Test_Valid_X509_Certificate},
        {"24 - SDLM - SDLM Invalid X509 certificate, missing TBS sequence", Test_X509_Certificate_Missing_TBS_Sequence},
        {"25 - SDLM - SDLM Valid X509 certificate with 128 Byte public key",Test_Valid_X509_Certificate_128BytePublicKey},

        CU_TEST_INFO_NULL
    };



static int init_sdlm_test_suite()
{
    return 0;
}

static int clean_sdlm_test_suite()
{
    return 0;
}

CU_SuiteInfo * get_sdlm_api_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[SDLM : Basic]", init_sdlm_test_suite, clean_sdlm_test_suite, sdlm_test_suites};
    return &this_suit_info;
}

void Test_01_01_SDLM(void)
{
    SDLM_MHCH_INT_SESSION_STATE int_state;
    SDLM_DECLARE_FUNCTION("Test_01_01_SDLM");
    int_state = SDLM_mhch_GetSessionState();

    /* Validate MHC SDLM */
    if ( int_state < SDLM_MHCH_INT_SESSION_STATE_RUNNING )
    {
        CU_FAIL("Test_01_01_SDLM UT Failed !!!! Reason: MHC SDLM NOT Running");
    }
    SDLM_LOG_INFO(("Test_01_01_SDLM Tested"));
}

void Test_01_02_SDLM(void)
{
    UBYTE               *data                    = NULL;
    STATUS              paitStatus               = OK;
    APP_INFO_LIST**     list                     = NULL;

    SDLM_DECLARE_FUNCTION("Test_01_02_SDLM");
    data = readfile("sdlm/pait_ex1.xml");

    if ( data != NULL )
    {
        list = SDLM_GetAppInfoList();
        paitStatus = SDLM_ParseXMLData(data, list);
        if ( paitStatus == OK )
        {
            CU_FAIL("Test_01_02_SDLM UT Failed !!!! Reason: PAIT has no appId");
        }
            SDLM_FreeCallback(data);
    }
    else
    {
        SDLM_LOG_APP(("pait data is parsed "));
    }
    SDLM_LOG_INFO(("Test_01_02_SDLM Tested"));
}


void Test_01_03_SDLM(void)
{
    UBYTE              *data                    = NULL;
    STATUS             paitStatus               = OK;
    APP_INFO_LIST**    list                     = NULL;

    SDLM_DECLARE_FUNCTION("Test_01_03_SDLM");
    data = readfile("sdlm/pait_ex2.xml");

    if ( data != NULL )
    {
        list = SDLM_GetAppInfoList();
        paitStatus = SDLM_ParseXMLData(data, list);
        if ( paitStatus == OK )
        {
            CU_FAIL("Test_01_03_SDLM UT Failed !!!! Reason: software type optional field and ver of PAIT are missing");
        }
        SDLM_FreeCallback(data);
    }
    else
    {
        SDLM_LOG_APP(("pait data is parsed "));
    }
    SDLM_LOG_INFO(("Test_01_03_SDLM Tested"));
}

void Test_01_04_SDLM(void)
{
    UBYTE               *data                     = NULL;
    STATUS              paitStatus                = OK;
    APP_INFO_LIST**     list                      = NULL;

    SDLM_DECLARE_FUNCTION("Test_01_04_SDLM");
    data = readfile("sdlm/pait_ex3.xml");

    if ( data != NULL )
    {
        list = SDLM_GetAppInfoList();
        paitStatus = SDLM_ParseXMLData(data, list);
        if ( paitStatus == OK )
        {
            CU_FAIL("Test_01_04_SDLM UT Failed !!!! Reason: signalling descriptor is missing")
        }
        SDLM_FreeCallback(data);
    }
    else
    {
        SDLM_LOG_APP(("pait data is parsed "));
    }
    SDLM_LOG_INFO(("Test_01_04_SDLM Tested"));
}

void Test_01_05_SDLM(void)
{
    UBYTE         *data       = NULL;
    char          *json_str   = NULL;
    STATUS         paitStatus = OK;
    APP_INFO_LIST** list      = NULL;
    APP_INFO_NODE* node;

    SDLM_DECLARE_FUNCTION("Test_01_05_SDLM");

    data = readfile("sdlm/pait.xml");

    if ( data != NULL )
    {
        list = SDLM_GetAppInfoList();
        paitStatus = SDLM_ParseXMLData(data, list);
        if ( paitStatus == OK )
        {
            if ( ( *list != NULL ) && ( (*list)->listSize > 0 ) )
            {
                node = (*list)->head;
                while ( node )
                {
                    json_str = SDLM_Create_vsCVTJSONMsg(node->appInfo);
                    if ( json_str == NULL )
                    {
                        CU_FAIL("Test_01_05_SDLM UT Failed !!!! Reason: appInfo vscvt conversion failed")
                    }
                    SDLM_FreeCallback( json_str );
                    node = node->next;
                }
            }
        }
        SDLM_FreeCallback(data);
    }
    else
    {
        SDLM_LOG_APP(("pait data is parsed "));
    }
    SDLM_LOG_INFO(("Test_01_05_SDLM Tested"));
}

void Test_01_06_SDLM(void)
{
    char              *json_str   = NULL;
    APPLICATION_INFO   app_info;

    SDLM_DECLARE_FUNCTION("Test_01_06_SDLM");

    memset(&app_info, 0, sizeof(APPLICATION_INFO));
    json_str = SDLM_Create_vsCVTJSONMsg(&app_info);

    if ( json_str != NULL )
    {
        CU_FAIL("Test_01_06_SDLM UT Failed !!!! Reason: appInfo is set to zero")
    }
    SDLM_LOG_INFO(("Test_01_06_SDLM Tested"));
}

void Test_01_07_SDLM(void)
{
    char             *json_str = NULL;
    APPLICATION_INFO  app_info;

    SDLM_DECLARE_FUNCTION("Test_01_07_SDLM");

    app_info.appID                                 = "PACKAGE";
    app_info.softwareType                          = "system";
    app_info.signallingData.transportData.protocol = TRANSPORT_PROTOCOL_HTTP;
    app_info.version                               = "0.1.1";
    app_info.signallingData.transportData.URI      = "www_com";

    json_str = SDLM_Create_vsCVTJSONMsg(&app_info);

    if ( json_str != NULL )
    {
        CU_FAIL("Test_01_06_SDLM UT Failed !!!! Reason: vsCVT source field is not set to MHC")
    }
    SDLM_LOG_INFO(("Test_01_07_SDLM Tested"));
}



static UBYTE* readfile(UBYTE* file_name)
{
    UBYTE              *ret=NULL;
    UBYTE              *data                    = NULL;
    ULONG              length                   = 0;
    ULONG              file_size                = 0;
    ULONG              file_id                  = 0;
    FFS_ERROR          ioStatus                 = FFS_ERR_OK;
    SDLM_DECLARE_FUNCTION("readfile");

    ioStatus = APIFFS_GetFileInfo(file_name,&file_id,&file_size);

    if ( ioStatus == FFS_ERR_OK )
    {
        length = file_size;
        data = (UBYTE*)SDLM_MallocCallback(length+2);
        if ( data != NULL )
        {
            ioStatus = APIFFS_Read((const ULONG)file_id, 0, data, &length);
            SDLM_LOG_INFO(("readfile length[%d] file_size[%d]",length, file_size));

            if ( ioStatus == FFS_ERR_OK && length == file_size )
            {
               SDLM_LOG_INFO(("readfile returns bytes[%d] ",strlen(data)));
               ret = data;
            }
            else
            {
                SDLM_LOG_ERROR(("ERROR IN APIFFS_Read "));
            }
        }
        else
        {
            SDLM_LOG_ERROR(("ERROR IN COPYING CONTENTS TO DATA BUFFER"));
        }
        APIFFS_Close((const ULONG)file_id);
   }
   else
   {
       SDLM_LOG_ERROR(("ERROR IN APIFFS_GetFileInfo "));
   }
   SDLM_LOG_INFO(("readfile ended"));
   return ret;
}

void Test_01_08_SDLM(void)
{
    SDLM_API_CLIENT_INFO client_info;
    SDLM_API_HANDLE      client_handle;
    SDLM_API_STATUS      status;

    SDLM_DECLARE_FUNCTION("Test_01_08_SDLM");

    memset(&client_info.app_name, 0, sizeof(client_info.app_name));
    strcpy(&client_info.app_name, "sdlm_service");

    status = SDLM_API_RegisterClient (NULL, &client_handle );
    if( status == SDLM_API_STATUS_OK )
    {
        CU_FAIL("Test_01_08_SDLM UT Failed !!!! Reason: Not checking for valid client_info")
    }

    status = SDLM_API_RegisterClient (&client_info, NULL );
    if( status == SDLM_API_STATUS_OK )
    {
        CU_FAIL("Test_01_08_SDLM UT Failed !!!! Reason: Not checking for valid client_handle")
    }

    status = SDLM_API_RegisterClient (&client_info, &client_handle );
    SDLM_LOG_INFO(("SDLM_API_RegisterClient got client_handle 0x%08X", client_handle));

    if( status != SDLM_API_STATUS_OK )
    {
        CU_FAIL("Test_01_08_SDLM UT Failed !!!! Reason: failure for valid params")
    }

    status = SDLM_API_UnRegisterClient (client_handle );
    SDLM_LOG_INFO(("SDLM_API_UnRegisterClient for client_handle 0x%08X", client_handle));

    if( status != SDLM_API_STATUS_OK )
    {
        CU_FAIL("Test_01_08_SDLM UT Failed !!!! Reason: failure for valid params")
    }
    status = SDLM_API_UnRegisterClient (client_handle );
    SDLM_LOG_INFO(("SDLM_API_UnRegisterClient invalid client_handle 0x%08X", client_handle));

    if( status == SDLM_API_STATUS_OK )
    {
        CU_FAIL("Test_01_08_SDLM UT Failed !!!! Reason: failure for invalid params")
    }
    SDLM_LOG_INFO(("Test_01_08_SDLM Tested"));
}

void Test_01_09_SDLM(void)
{
    UBYTE                count;
    SDLM_API_CLIENT_INFO client_info;
    SDLM_API_HANDLE      client_handle[SDLM_INT_MAX_CLIENTS];
    SDLM_API_STATUS      status;

    SDLM_DECLARE_FUNCTION("Test_01_09_SDLM");

    memset(&client_info.app_name, 0, sizeof(client_info.app_name));
    strcpy(&client_info.app_name, "sdlm_service");

    for (count = 0; count < SDLM_INT_MAX_CLIENTS ; count++)
    {
        status = SDLM_API_RegisterClient (&client_info, &client_handle[count] );
        SDLM_LOG_INFO(("SDLM_API_RegisterClient got client_handle 0x%08X for count:%d", client_handle[count], count));

        if( status != SDLM_API_STATUS_OK )
        {
            CU_FAIL("Test_01_09_SDLM UT Failed !!!! Reason: SDLM_API_RegisterClient failed")
        }
    }

    for (count = 0; count < SDLM_INT_MAX_CLIENTS ; count++)
    {
        status = SDLM_API_UnRegisterClient (client_handle[count] );
        SDLM_LOG_INFO(("SDLM_API_UnRegisterClient client_handle 0x%08X", client_handle[count]));

        if( status != SDLM_API_STATUS_OK )
        {
            CU_FAIL("Test_01_09_SDLM UT Failed !!!! Reason: SDLM_API_UnRegisterClient failed")
        }

    }

    SDLM_LOG_INFO(("Test_01_09_SDLM Tested"));
}

void Test_01_10_SDLM(void)
{
    SDLM_API_CLIENT_INFO  client_info;
    SDLM_API_HANDLE       client_handle;
    SDLM_API_STATUS       status;
    SDLM_API_STATUS       download_status;

    SDLM_DECLARE_FUNCTION("Test_01_10_SDLM");

    memset(&client_info.app_name, 0, sizeof(client_info.app_name));
    strcpy(&client_info.app_name, "sdlm_service");

    status = SDLM_API_RegisterClient (&client_info, &client_handle );
    SDLM_LOG_INFO(("SDLM_API_RegisterClient got client_handle 0x%08X", client_handle));

    if( status == SDLM_API_STATUS_OK )
    {
        download_status = SDLM_API_StartDownload( client_handle,"keyapp","/tmp/config/sdlm/keyapp.zip" );
        if( download_status != SDLM_API_STATUS_OK )
        {
            CU_FAIL("Test_01_10_SDLM UT Failed !!!! Reason: download of valid module failed")
        }
    }
    else
    {
        CU_FAIL("Test_01_10_SDLM UT Failed !!!! Reason: SDLM_API_RegisterClient failed")
    }
    status = SDLM_API_UnRegisterClient (client_handle );
    SDLM_LOG_INFO(("SDLM_API_UnRegisterClient client_handle 0x%08X", client_handle));

    if( status != SDLM_API_STATUS_OK )
    {
        CU_FAIL("Test_01_10_SDLM UT Failed !!!! Reason: SDLM_API_UnRegisterClient failed")
    }

    SDLM_LOG_INFO(("Test_01_10_SDLM Tested"));
}

void Test_01_11_SDLM(void)
{
    SDLM_API_CLIENT_INFO  client_info;
    SDLM_API_HANDLE       client_handle;
    SDLM_API_STATUS       status;
    SDLM_API_STATUS       download_status;

    SDLM_DECLARE_FUNCTION("Test_01_11_SDLM");

    memset(&client_info.app_name, 0, sizeof(client_info.app_name));
    strcpy(&client_info.app_name, "sdlm_service");

    client_handle  = 0;
    download_status = SDLM_API_StartDownload( client_handle,"keyapp","/tmp/config/sdlm/keyapp.zip" );
    if( download_status == SDLM_API_STATUS_OK )
    {
        CU_FAIL("Test_01_11_SDLM UT Failed !!!! Reason: invalid client handle success")
    }

    status = SDLM_API_RegisterClient (&client_info, &client_handle );
    SDLM_LOG_INFO(("SDLM_API_RegisterClient got client_handle 0x%08X ", client_handle));
    if( status == SDLM_API_STATUS_OK )
    {
        download_status = SDLM_API_StartDownload( client_handle,"helloWorld","/tmp/config/sdlm/helloWorld.zip" );
        if( download_status == SDLM_API_STATUS_OK )
        {
            CU_FAIL("Test_01_11_SDLM UT Failed !!!! Reason: invalid module download success")
        }
    }
    else
    {
        CU_FAIL("Test_01_11_SDLM UT Failed !!!! Reason: SDLM_API_RegisterClient failed")
    }

    status = SDLM_API_UnRegisterClient (client_handle );
    SDLM_LOG_INFO(("SDLM_API_UnRegisterClient client_handle 0x%08X", client_handle));

    if( status != SDLM_API_STATUS_OK )
    {
        CU_FAIL("Test_01_11_SDLM UT Failed !!!! Reason: SDLM_API_UnRegisterClient failed")
    }

    SDLM_LOG_INFO(("Test_01_11_SDLM Tested"));
}

void Test_01_12_SDLM(void)
{
    SDLM_API_CLIENT_INFO  client_info;
    SDLM_API_HANDLE       client_handle;
    SDLM_API_STATUS       status;
    SDLM_API_STATUS       download_status;

    SDLM_DECLARE_FUNCTION("Test_01_12_SDLM");

    memset(&client_info.app_name, 0, sizeof(client_info.app_name));
    strcpy(&client_info.app_name, "sdlm_service");

    status = SDLM_API_RegisterClient (&client_info, &client_handle );
    SDLM_LOG_INFO(("SDLM_API_RegisterClient got client_handle 0x%08X ", client_handle));
    if( status == SDLM_API_STATUS_OK )
    {
        download_status = SDLM_API_StartDownload( client_handle,"SampleLibPid","/tmp/config/sdlm/SampleLibPid.zip" );
        if( download_status != SDLM_API_STATUS_OK )
        {
            CU_FAIL("Test_01_11_SDLM UT Failed !!!! Reason: download of module failed")
        }

        download_status = SDLM_API_StopDownload( client_handle,"SampleLibPid" );
        if( download_status != SDLM_API_STATUS_OK )
        {
            CU_FAIL("Test_01_12_SDLM UT Failed !!!! Reason: stop download of module failed")
        }
    }
    else
    {
        CU_FAIL("Test_01_12_SDLM UT Failed !!!! Reason: SDLM_API_RegisterClient failed")
    }

    status = SDLM_API_UnRegisterClient (client_handle );
    SDLM_LOG_INFO(("SDLM_API_UnRegisterClient client_handle 0x%08X", client_handle));
    if( status != SDLM_API_STATUS_OK )
    {
        CU_FAIL("Test_01_12_SDLM UT Failed !!!! Reason: SDLM_API_UnRegisterClient failed")
    }

    SDLM_LOG_INFO(("Test_01_12_SDLM Tested"));
}

void Test_01_13_SDLM(void)
{
    SDLM_API_CLIENT_INFO  client_info;
    SDLM_API_HANDLE       client_handle;
    SDLM_API_STATUS       status;
    SDLM_API_STATUS       download_status;

    SDLM_DECLARE_FUNCTION("Test_01_13_SDLM");

    memset(&client_info.app_name, 0, sizeof(client_info.app_name));
    strcpy(&client_info.app_name, "sdlm_service");

    status = SDLM_API_RegisterClient (&client_info, &client_handle );
    SDLM_LOG_INFO(("SDLM_API_RegisterClient got client_handle 0x%08X ", client_handle));
    if( status == SDLM_API_STATUS_OK )
    {
        download_status = SDLM_API_StopDownload( client_handle,"helloWorld" );
        if( download_status == SDLM_API_STATUS_OK )
        {
            CU_FAIL("Test_01_13_SDLM UT Failed !!!! Reason: stop download of module failed")
        }
    }
    else
    {
        CU_FAIL("Test_01_13_SDLM UT Failed !!!! Reason: SDLM_API_RegisterClient failed")
    }

    status = SDLM_API_UnRegisterClient (client_handle);
    SDLM_LOG_INFO(("SDLM_API_UnRegisterClient client_handle 0x%08X", client_handle));
    if( status != SDLM_API_STATUS_OK )
    {
        CU_FAIL("Test_01_13_SDLM UT Failed !!!! Reason: SDLM_API_UnRegisterClient failed")
    }

    SDLM_LOG_INFO(("Test_01_13_SDLM Tested"));
}

void Test_01_14_SDLM(void)
{
    SDLM_API_CLIENT_INFO      client_info;
    SDLM_API_HANDLE           client_handle;
    SDLM_API_STATUS           client_status;
    SDLM_API_STATUS           status;
    SDLM_API_DOWNLOAD_STATUS  download_status;

    SDLM_DECLARE_FUNCTION("Test_01_14_SDLM");

    memset(&client_info.app_name, 0, sizeof(client_info.app_name));
    strcpy(&client_info.app_name, "sdlm_service");

    client_status = SDLM_API_RegisterClient (&client_info, &client_handle );
    SDLM_LOG_INFO(("SDLM_API_RegisterClient got client_handle 0x%08X ", client_handle));
    if(client_status == SDLM_API_STATUS_OK )
    {
        status = SDLM_API_GetDownloadStatus( client_handle,"keyapp",&download_status );
        if( status != SDLM_API_STATUS_OK )
        {
            CU_FAIL("Test_01_14_SDLM UT Failed !!!! Reason: GetDownloadStatus failed")
        }
    }
    else
    {
        CU_FAIL("Test_01_14_SDLM UT Failed !!!! Reason: SDLM_API_RegisterClient failed")
    }

    client_status = SDLM_API_UnRegisterClient (client_handle);
    SDLM_LOG_INFO(("SDLM_API_UnRegisterClient client_handle 0x%08X", client_handle));
    if( client_status != SDLM_API_STATUS_OK )
    {
        CU_FAIL("Test_01_14_SDLM UT Failed !!!! Reason: SDLM_API_UnRegisterClient failed")
    }

    SDLM_LOG_INFO(("Test_01_14_SDLM Tested"));
}

void Test_01_15_SDLM(void)
{
    SDLM_API_CLIENT_INFO      client_info;
    SDLM_API_HANDLE           client_handle;
    SDLM_API_STATUS           client_status;
    SDLM_API_STATUS           status;
    SDLM_API_DOWNLOAD_STATUS  download_status;

    SDLM_DECLARE_FUNCTION("Test_01_15_SDLM");

    memset(&client_info.app_name, 0, sizeof(client_info.app_name));
    strcpy(&client_info.app_name, "sdlm_service");

    client_status = SDLM_API_RegisterClient (&client_info, &client_handle );
    SDLM_LOG_INFO(("SDLM_API_RegisterClient got client_handle 0x%08X ", client_handle));
    if(client_status == SDLM_API_STATUS_OK )
    {
        status = SDLM_API_GetDownloadStatus( client_handle,"helloWorld",&download_status );
        if( status == SDLM_API_STATUS_OK )
        {
            CU_FAIL("Test_01_15_SDLM UT Failed !!!! Reason: GetDownloadStatus failed")
        }
    }
    else
    {
        CU_FAIL("Test_01_15_SDLM UT Failed !!!! Reason: SDLM_API_RegisterClient failed")
    }

    client_status = SDLM_API_UnRegisterClient (client_handle);
    SDLM_LOG_INFO(("SDLM_API_UnRegisterClient client_handle 0x%08X", client_handle));
    if( client_status != SDLM_API_STATUS_OK )
    {
        CU_FAIL("Test_01_15_SDLM UT Failed !!!! Reason: SDLM_API_UnRegisterClient failed")
    }

    SDLM_LOG_INFO(("Test_01_15_SDLM Tested"));
}

void Test_01_16_SDLM(void)
{
    STATUS              paitStatus               = OK;
    UBYTE               *data                    = NULL;
    APP_INFO_LIST       **list;

    SDLM_DECLARE_FUNCTION("Test_01_16_SDLM");

    MHC_MOCK_SendModuleVersionChangedEvent();
    /* TODO: (pkarnama) file operations are failing when using mock APIFFS_GetFileInfo */
    data = readfile("resources/pait_ver2.xml");

    if ( data != NULL )
    {
        list = SDLM_GetAppInfoList();
        paitStatus = SDLM_ParseXMLData(data, list);

        SDLM_LOG_INFO(("SDLM_ParseXMLData returns paitStatus[%x]", paitStatus));
        SDLM_FreeCallback(data);
    }

    if (paitStatus == SYSTEM_STATUS_OK)
    {
        SDLM_LOG_INFO((" pait version is [%d]",((*list)->version)));
        if ( ((*list)->version) != PAIT_FILE_VERSION_TWO_NUM )
        {
            CU_FAIL("Test_01_16_SDLM UT Failed !!!! Reason: pait version mismatch");
        }
        SDLM_LOG_INFO(("Test_01_16_SDLM Tested"));
    }
    else
    {
        CU_FAIL("Test_01_16_SDLM UT Failed !!!! Reason: pait parsing fails");
    }

}


void UpdatePAITFileinCarousel()
{
    UBYTE                   *dest_path  ;
    UBYTE                   *src_path  ;
    int                     dest_file_desc,dest_write;
    UBYTE                   *src_file_desc;
    FILE *fp;

    SDLM_DECLARE_FUNCTION("UpdatePAITFileinCarousel");

    src_file_desc = readfile("resources/pait_ver2.xml");

    if ( src_file_desc != NULL )
    {
        fp = fopen("/tmp/sdlm/pait.xml" , "w+" );
        if ( fp != NULL )
        {
            dest_write = fwrite(src_file_desc, 1 , strlen(src_file_desc), fp);
            SDLM_LOG_INFO(("size of the buffer is %d",strlen(src_file_desc)));

            if ( dest_write != -1)
            {
                if ( fclose(fp) != 0 )
                {
                    SDLM_LOG_ERROR(("failed in file close"));
                }
            }
            else
            {
                SDLM_LOG_ERROR(("failed in file write"));
            }
        }
        else
        {
            SDLM_LOG_ERROR(("failed in file open"));
        }
        SDLM_FreeCallback(src_file_desc);
    }
    else
    {
        SDLM_LOG_ERROR(("failed in file read"));
    }
}

void Test_01_17_SDLM(void)
{
    SDLM_API_CLIENT_INFO      client_info;
    SDLM_API_HANDLE           client_handle;
    SDLM_API_STATUS           client_status;
    SDLM_API_STATUS           status;
    SDLM_API_DOWNLOAD_STATUS  download_status;
    SDLM_API_PLATFORM_VERSION_INFO version = {0};

    SDLM_DECLARE_FUNCTION("Test_01_17_SDLM");

    memset(&client_info.app_name, 0, sizeof(client_info.app_name));
    strcpy(&client_info.app_name, "sdlm_service");

    client_status = SDLM_API_RegisterClient (&client_info, &client_handle );
    SDLM_LOG_INFO(("SDLM_API_RegisterClient got client_handle 0x%08X ", client_handle));
    if(client_status == SDLM_API_STATUS_OK )
    {
        /* Test with invalid param version*/
        status = SDLM_API_GetPlatformVersion( client_handle, NULL );
        if( status == SDLM_API_STATUS_OK )
        {
            CU_FAIL("Test_01_17_SDLM UT Failed !!!! Reason:Passed with invalid param version")
        }


        /* test with all valid params */
        status = SDLM_API_GetPlatformVersion( client_handle, &version );
        if( status != SDLM_API_STATUS_OK )
        {
            CU_FAIL("Test_01_17_SDLM UT Failed !!!! Reason: GetFirmwareVersion failed")
        }
        else
        {
            SDLM_LOG_INFO(("SDLM_API_GetPlatformVersion returns version[%s]", version.version ));
        }
    }
    else
    {
        CU_FAIL("Test_01_17_SDLM UT Failed !!!! Reason: SDLM_API_RegisterClient failed")
    }

    client_status = SDLM_API_UnRegisterClient (client_handle);
    SDLM_LOG_INFO(("SDLM_API_UnRegisterClient client_handle 0x%08X", client_handle));
    if( client_status != SDLM_API_STATUS_OK )
    {
        CU_FAIL("Test_01_17_SDLM UT Failed !!!! Reason: SDLM_API_UnRegisterClient failed")
    }

    /*Test with invalid param client_handle*/
    status = SDLM_API_GetPlatformVersion( client_handle, &version );
    if( status == SDLM_API_STATUS_OK )
    {
        CU_FAIL("Test_01_17_SDLM UT Failed !!!! Reason:Passed with invalid param client_handle")
    }

    SDLM_LOG_INFO(("Test_01_17_SDLM Tested"));
}

void Test_01_18_SDLM(void)
{
    SDLM_API_CLIENT_INFO      client_info;
    SDLM_API_HANDLE           client_handle;
    SDLM_API_STATUS           client_status;
    SDLM_API_STATUS           status;
    uint16_t                           download_percent;

    SDLM_DECLARE_FUNCTION("Test_01_18_SDLM");

    memset(&client_info.app_name, 0, sizeof(client_info.app_name));
    strcpy(&client_info.app_name, "sdlm_service");

    client_status = SDLM_API_RegisterClient (&client_info, &client_handle );
    SDLM_LOG_INFO(("SDLM_API_RegisterClient got client_handle 0x%08X ", client_handle));
    if(client_status == SDLM_API_STATUS_OK )
    {
        status = SDLM_API_GetDownloadPercent (client_handle,"keyapp",&download_percent );
        if( status != SDLM_API_STATUS_OK )
        {
            CU_FAIL("Test_01_18_SDLM UT Failed !!!! Reason: SDLM_API_GetDownloadPercent failed")
        }
    }
    else
    {
        CU_FAIL("Test_01_18_SDLM UT Failed !!!! Reason: SDLM_API_RegisterClient failed")
    }

    client_status = SDLM_API_UnRegisterClient (client_handle);
    SDLM_LOG_INFO(("SDLM_API_UnRegisterClient client_handle 0x%08X", client_handle));
    if( client_status != SDLM_API_STATUS_OK )
    {
        CU_FAIL("Test_01_18_SDLM UT Failed !!!! Reason: SDLM_API_UnRegisterClient failed")
    }

    SDLM_LOG_INFO(("Test_01_18_SDLM Tested"));
}

void Test_01_19_SDLM(void)
{
    SDLM_API_CLIENT_INFO      client_info;
    SDLM_API_HANDLE           client_handle;
    SDLM_API_STATUS           client_status;
    SDLM_API_STATUS           status;
    uint16_t                            download_percent;

    SDLM_DECLARE_FUNCTION("Test_01_19_SDLM");

    memset(&client_info.app_name, 0, sizeof(client_info.app_name));
    strcpy(&client_info.app_name, "sdlm_service");

    client_status = SDLM_API_RegisterClient (&client_info, &client_handle );
    SDLM_LOG_INFO(("SDLM_API_RegisterClient got client_handle 0x%08X ", client_handle));
    if(client_status == SDLM_API_STATUS_OK )
    {
        status = SDLM_API_GetDownloadPercent (client_handle,"helloWorld",&download_percent );
        if( status == SDLM_API_STATUS_OK )
        {
            CU_FAIL("Test_01_19_SDLM UT Failed !!!! Reason: SDLM_API_GetDownloadPercent failed")
        }
    }
    else
    {
        CU_FAIL("Test_01_19_SDLM UT Failed !!!! Reason: SDLM_API_RegisterClient failed")
    }

    client_status = SDLM_API_UnRegisterClient (client_handle);
    SDLM_LOG_INFO(("SDLM_API_UnRegisterClient client_handle 0x%08X", client_handle));
    if( client_status != SDLM_API_STATUS_OK )
    {
        CU_FAIL("Test_01_19_SDLM UT Failed !!!! Reason: SDLM_API_UnRegisterClient failed")
    }
}

void Test_01_20_SDLM(void)
{
    SDLM_API_CLIENT_INFO      client_info;
    SDLM_API_HANDLE           client_handle;
    SDLM_API_STATUS           client_status;
    SDLM_API_STATUS           status;
    SDLM_PAIT_MODULE_STATUS   pait_status ;

    SDLM_DECLARE_FUNCTION("Test_01_20_SDLM");

    memset(&client_info.app_name, 0, sizeof(client_info.app_name));
    strcpy(&client_info.app_name, "sdlm_service");

    client_status = SDLM_API_RegisterClient (&client_info, &client_handle );
    SDLM_LOG_INFO(("SDLM_API_RegisterClient got client_handle 0x%08X ", client_handle));

    if(client_status == SDLM_API_STATUS_OK )
    {
        status = SDLM_API_GetPAITStatus( client_handle, NULL );
        CU_ASSERT( status != SDLM_API_STATUS_OK )

        status = SDLM_API_GetPAITStatus( client_handle,&pait_status );
        if( status != SDLM_API_STATUS_OK )
        {
            SDLM_LOG_INFO(("Failure status for SDLM_API_GetPAITStatus is : %d", pait_status ));
            CU_FAIL("Test_01_20_SDLM UT Failed !!!! Reason: GetPaitStatus failed")
        }
        else
        {
            SDLM_LOG_INFO(("SDLM_API_GetPAITStatus returns status : %d", pait_status ));
        }
    }
    else
    {
        CU_FAIL("Test_01_20_SDLM UT Failed !!!! Reason: SDLM_API_RegisterClient failed")
    }

    client_status = SDLM_API_UnRegisterClient (client_handle);
    SDLM_LOG_INFO(("SDLM_API_UnRegisterClient client_handle 0x%08X", client_handle));
    if( client_status != SDLM_API_STATUS_OK )
    {
        CU_FAIL("Test_01_20_SDLM UT Failed !!!! Reason: SDLM_API_UnRegisterClient failed")
    }

    /*Test with invalid param client_handle*/
    status = SDLM_API_GetPAITStatus( client_handle, &pait_status );
    CU_ASSERT( status != SDLM_API_STATUS_OK )

    SDLM_LOG_INFO(("Test_01_20_SDLM Tested"));

}

void Test_01_21_SDLM(void)
{
    SDLM_API_CLIENT_INFO      client_info;
    SDLM_API_HANDLE           client_handle;
    SDLM_API_STATUS           client_status;
    SDLM_API_STATUS           status;
    SDLM_PAIT_MODULE_STATUS   pait_status ;

    SDLM_DECLARE_FUNCTION("Test_01_21_SDLM");

    memset(&client_info.app_name, 0, sizeof(client_info.app_name));
    strcpy(&client_info.app_name, "sdlm_service");

    client_status = SDLM_API_RegisterClient (&client_info, &client_handle );
    SDLM_LOG_INFO(("SDLM_API_RegisterClient got client_handle 0x%08X ", client_handle));

    if(client_status == SDLM_API_STATUS_OK )
    {
        status = SDLM_API_VerifyPackageSignature(client_handle, "QSampleApp1p0.crx", "/tmp/config/sdlm/QSampleApp1p0.crx");
        if( status != SDLM_API_STATUS_OK )
        {
            SDLM_LOG_INFO(("Failure status for SDLM_API_ParseCRX is : %d", status ));
            CU_FAIL("Test_01_21_SDLM UT Failed !!!! Reason: SDLM_API_ParseCRX failed")
        }
        else
        {
            SDLM_LOG_INFO(("SDLM_API_ParseCRX returns status : %d", status ));
        }
    }
    else
    {
        CU_FAIL("Test_01_21_SDLM UT Failed !!!! Reason: SDLM_API_RegisterClient failed")
    }

    client_status = SDLM_API_UnRegisterClient (client_handle);
    SDLM_LOG_INFO(("SDLM_API_UnRegisterClient client_handle 0x%08X", client_handle));
    if( client_status != SDLM_API_STATUS_OK )
    {
        CU_FAIL("Test_01_21_SDLM UT Failed !!!! Reason: SDLM_API_UnRegisterClient failed")
    }

    SDLM_LOG_INFO(("Test_01_21_SDLM"));
}

void Test_01_22_SDLM(void)
{
    SDLM_API_CLIENT_INFO      client_info;
    SDLM_API_HANDLE           client_handle;
    SDLM_API_STATUS           client_status;
    SDLM_API_STATUS           status;
    SDLM_PAIT_MODULE_STATUS   pait_status ;

    SDLM_DECLARE_FUNCTION("Test_01_22_SDLM");

    memset(&client_info.app_name, 0, sizeof(client_info.app_name));
    strcpy(&client_info.app_name, "sdlm_service");

    client_status = SDLM_API_RegisterClient (&client_info, &client_handle );
    SDLM_LOG_INFO(("SDLM_API_RegisterClient got client_handle 0x%08X ", client_handle));

    if(client_status == SDLM_API_STATUS_OK )
    {
        status = SDLM_API_VerifyPackageSignature(client_handle, "QSampleApp1p0_invalid.crx", "/tmp/config/sdlm/QSampleApp1p0_invalid.crx");
        if( status == SDLM_API_STATUS_OK )
        {
            SDLM_LOG_INFO(("Failure status for SDLM_API_VerifyPackageSignature is : %d", status ));
            CU_FAIL("Test_01_22_SDLM UT Failed !!!! Reason: SDLM_API_VerifyPackageSignature failed")
        }
        else
        {
            SDLM_LOG_INFO(("SDLM_API_VerifyPackageSignature returns status : %d", status ));
        }
    }
    else
    {
        CU_FAIL("Test_01_22_SDLM UT Failed !!!! Reason: SDLM_API_RegisterClient failed")
    }

    client_status = SDLM_API_UnRegisterClient (client_handle);
    SDLM_LOG_INFO(("SDLM_API_UnRegisterClient client_handle 0x%08X", client_handle));
    if( client_status != SDLM_API_STATUS_OK )
    {
        CU_FAIL("Test_01_22_SDLM UT Failed !!!! Reason: SDLM_API_UnRegisterClient failed")
    }

    SDLM_LOG_INFO(("Test_01_22_SDLM"));
}

uint8_t *readFile(char *fileName, char * mode, int *sz);

uint8_t *readFile(char *fileName, char * mode, int *sz)
{
    uint8_t *buff = NULL;;
    long fsize = 0;
    FILE *fp = NULL;
    fp = fopen(fileName, mode);

    fseek(fp, 0, SEEK_END);
    fsize = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    buff = calloc(1, fsize);

    *sz = fread(buff, 1U, fsize, fp);

    return buff;
}

#define SAFE_FREE(x)   if (x) free(x);

void Test_Valid_X509_Certificate( void )
{
    STATUS status = ERROR;
    uint8_t *cert = NULL;
    X509 x509 = { 0 };
    int32_t sz = 0;

    SDLM_DECLARE_FUNCTION("Test_Valid_X509_Certificate");

    cert = readFile("/tmp/config/sdlm/certificate.der", "rb", &sz);

    SDLM_LOG_INFO(("File size = %d", sz))

    status = X509_GetX509(cert, &x509);

    SDLM_LOG_INFO(("X509_GetX509 status = %d", status));

    SDLM_LOG_INFO(("pub_key_len = %d", x509.pub_key_len));

    CU_ASSERT(OK == status);
    // header length : 5
    // modulus length : 256
    // exponent length : 3
    CU_ASSERT(264 == x509.pub_key_len);

    SAFE_FREE(x509.public_key);
    SAFE_FREE(x509.signature_bytes);
    SAFE_FREE(cert);
}

void Test_X509_Certificate_Missing_TBS_Sequence( void )
{
    STATUS status = ERROR;
    uint8_t *cert = NULL;
    X509 x509 = { 0 };
    int32_t sz = 0;

    SDLM_DECLARE_FUNCTION("Test_Valid_X509_Certificate");

    cert = readFile("/tmp/config/sdlm/certificateMissingTBSSeq.der", "rb", &sz);

    SDLM_LOG_INFO(("File size = %d", sz))

    status = X509_GetX509(cert, &x509);

    SDLM_LOG_INFO(("X509_GetX509 status = %d", status));

    SDLM_LOG_INFO(("pub_key_len = %d", x509.pub_key_len));

    CU_ASSERT(ERROR == status);
    CU_ASSERT(0 == x509.pub_key_len);

    SAFE_FREE(x509.public_key);
    SAFE_FREE(x509.signature_bytes);
    SAFE_FREE(cert);
}

void Test_Valid_X509_Certificate_128BytePublicKey( void )
{
    STATUS status = ERROR;
    uint8_t *cert = NULL;
    X509 x509 = { 0 };
    int32_t sz = 0;

    SDLM_DECLARE_FUNCTION("Test_Valid_X509_Certificate");

    cert = readFile("/tmp/config/sdlm/certificatePubKey128.der", "rb", &sz);

    SDLM_LOG_INFO(("File size = %d", sz))

    status = X509_GetX509(cert, &x509);

    SDLM_LOG_INFO(("X509_GetX509 status = %d", status));

    SDLM_LOG_INFO(("pub_key_len = %d", x509.pub_key_len));

    CU_ASSERT(OK == status);
    // header length : 5
    // modulus length : 128
    // exponent length : 3
    CU_ASSERT(136 == x509.pub_key_len);

    SAFE_FREE(x509.public_key);
    SAFE_FREE(x509.signature_bytes);
    SAFE_FREE(cert);
}

