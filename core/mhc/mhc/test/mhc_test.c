/* Test file to check the MHC functionality */

#include "mhc_port.h"
#include "mhc_internal.h"
#include "mhc_utils.h"
#include "xtvfsapi.h"

#define MHC_DIAG_ID     (g_mhc_cuint_logging_id)

void MHC_DEMO_ClientListener(
                    MHC_API_HANDLE_TYPE handle_type,
                    MHC_API_HANDLE      handle,
                    MHC_API_EVENT       event,
                    MHC_API_TAG         payload );
void MHC_DEMO_CreateClient(void);
void MHC_DEMO_HandleJPEGPromo(ULONG xconn,USHORT module_id_1,USHORT module_id_2);
void MHC_TEST_CreateClient();
void MHC_TEST_CreateClientGeneral(USHORT client_index);

void MHC_TEST_ClientListener(
                    MHC_API_HANDLE_TYPE handle_type,
                    MHC_API_HANDLE      handle,
                    MHC_API_EVENT       event,
                    MHC_API_TAG         payload );

void MHC_TEST_CreateSession(
                    UBYTE app_id,
                    USHORT PID,
                    ULONG xconn);
void MHC_TEST_CreateSessionGeneral(
                    USHORT session_index,
                    USHORT PID,
                    ULONG xconn,
                    USHORT client_index);

void MHC_TEST_OpenModule(USHORT mod_id);
void MHC_TEST_OpenModuleGeneral(
                USHORT module_index,
                USHORT client_index,
                USHORT session_index);

void MHC_TEST_Func1(USHORT PID, ULONG xconn);
void MHC_TEST_Destroy(void);
void MHC_TEST_MonitorFunc(void);
void MHC_TEST_CreateFunc(USHORT PID, ULONG xconn);
void MHC_TEST_DestroyFunc(void);

static MHC_API_STATUS f_status;
static MHC_API_CLIENT_INFO f_client_info;
static MHC_API_HANDLE f_client_handle;

static MHC_API_HANDLE f_session_handle;
static MHC_API_SESSION_INFO f_session_info;

static MHC_API_HANDLE f_module_handle;
static MHC_API_MODULE_INFO f_module_info;
static MHC_API_MODULE_INFO f_module_info_jpegpromo[2];
static MHC_API_HANDLE f_module_handle_1;
static MHC_API_HANDLE f_module_handle_2;

static ULONG mhc_test_handle_array[3][4][4];

static UBYTE f_mhc_appln_id = 0;

void MHC_DEMO_CreateClient(void)
{
    f_client_info.app_name[0] = 'M';
    f_client_info.app_name[1] = 'H';
    f_client_info.app_name[2] = '.';
    f_client_info.app_name[3] = 'I';
    f_client_info.app_name[4] = 'T';
    f_client_info.app_name[5] = 'V';
    f_client_info.app_name[6] = '.';
    f_client_info.app_name[7] = '1';
    f_client_info.app_name[8] = 0;
    f_client_info.listener = MHC_DEMO_ClientListener;
    f_status = MHC_API_CLIENT_CreateClient(&f_client_info, &f_client_handle);
    if (f_status != MHC_API_STATUS_OK)
    {
        printf("MHC_ERROR: MHC Client creation failed with status: 0x%0X\n", f_status);
    }
    else
    {
        printf("MHC_TRACE: MHC Client created successfully, client handle: 0x%X\n", f_client_handle);
    }
}
void MHC_DEMO_ClientListener (
                    MHC_API_HANDLE_TYPE handle_type,
                    MHC_API_HANDLE      handle,
                    MHC_API_EVENT       event,
                    MHC_API_TAG         payload )
{
    MHC_API_MODULE_DATA   *                 new_module_data;
    UBYTE   *                               file_data;
    UBYTE file_buffer[30];
    USHORT num_bytes;
    SHORT   file_handle;
    switch (handle_type)
    {
        case MHC_API_HANDLE_TYPE_CLIENT:
            switch(event)
            {
                case MHC_API_EVENT_CLIENT_APPLICATION_FOUND:
                {
                    MHC_API_APPLICATION_INFO *app_info = (MHC_API_APPLICATION_INFO *)payload;

                    printf("MHC TRACE: APPLICATION FOUND for media connection %d App Info: %d.%d.%d.%s\n", app_info->media_connection,
                        app_info->app_id,
                        app_info->app_block_size,
                        app_info->app_pid,
                        app_info->app_name);

                }
                    break;

                case MHC_API_EVENT_CLIENT_APPLICATION_NOT_FOUND:
                {
                    MHC_API_APPLICATION_INFO *app_info = (MHC_API_APPLICATION_INFO *)payload;

                    printf("MHC TRACE: APPLICATION NOT FOUND for media connection %d\n", app_info->media_connection);
                }
                    break;

                default:
                    printf("MHC_TRACE: CLIENT notification from MHC Handle: 0x%0X, Event: 0x%0X, Payload: 0x%0X\n", handle, event, payload);
                    break;
            }
            break;

        case MHC_API_HANDLE_TYPE_SESSION:
            printf("MHC_TRACE: SESSION notification from MHC Handle: 0x%0X, Event: 0x%0X, Payload: 0x%0X\n", handle, event, payload);
            break;

        case MHC_API_HANDLE_TYPE_MODULE:
            switch (event)
            {
                case MHC_API_EVENT_MODULE_OPENED:
                {
                    ULONG data_index = 0;

                    new_module_data = (MHC_API_MODULE_DATA *)payload;
                    printf("MHC_TRACE: MODULE notification from MHC->Data_ptr: %d, Data Length: 0x%0X \n",new_module_data->data,new_module_data->data_length.lsb);

                    if(f_module_info.storage_type == MHC_API_MODULE_STORAGE_TYPE_HDD)
                    {
                    if(MHC_XTVFS_OpenFile(
                        (BYTE * )f_module_info.storage.file_path,
                        (LONG * )f_module_info.block_size,
                        &file_handle) == MHC_API_STATUS_OK)
                    {
                        if((num_bytes = XTVFS_Read(
                            (xtvfsFile) file_handle,
                            (char *) file_buffer,
                            (int) f_module_info.block_size)) != -1)
                        {
                         printf("\n***** Start of the data : num_bytes = %d ****\n",num_bytes);

                            for( data_index = 0; data_index < f_module_info.block_size; data_index++)
                            {
                                printf(" 0x%02x", file_buffer[data_index]);
                            }

                        }
                     }

                    }
                    else if(f_module_info.storage_type == MHC_API_MODULE_STORAGE_TYPE_RAM)
                    {
                        printf("\n***** Start of the data ****\n");
                    for( data_index = 0; data_index < new_module_data->data_length.lsb; data_index++)
                    {
                        printf(" 0x%02x", new_module_data->data[data_index]);
                    }

                    }
                    printf("\n***** End of the data ****\n");

                    f_status = MHC_API_MODULE_CloseModule(f_module_handle);
                    if (f_status != MHC_API_STATUS_OK)
                    {
                        printf("MHC_ERROR: MHC_API_MODULE_CloseModule failed with status: 0x%0X\n", f_status);
                    }
                    else
                    {
                        printf("MHC_TRACE: MHC Module closed successfully \n");


                    }
                }
                break;
                case MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS:
                {
        printf("MHC_TRACE: MODULE Closed notification from MHC Handle: 0x%0X, Event: 0x%0X, Payload: 0x%0X\n", handle, event, payload);
                }
                break;
                default:
                    printf("MHC_TRACE: MODULE notification from MHC Handle: 0x%0X, Event: 0x%0X, Payload: 0x%0X\n", handle, event, payload);
                    break;

            }
            break;

        default:
            printf("MHC_ERROR: Received invalid notification from MHC Handle Type: 0x%0X, Handle: 0x%0X, Event: 0x%0X, Payload: 0x%0X\n",
                handle_type, handle, event, payload);
            break;
    }
}
void MHC_DEMO_HandleJPEGPromo(ULONG xconn,USHORT module_id_1,USHORT module_id_2)
{
    do
    {
        if (f_client_handle == 0)
        {
            printf("MHC_ERROR: MHC Client is not created\n");
            break;
        }
        else
        {
            if(f_session_handle != 0)
            {
                f_status = MHC_API_SESSION_DestroySession(f_session_handle);
            }
            if (f_status != MHC_API_STATUS_OK)
            {
                printf("MHC_ERROR: MHC Session deletion failed with status: 0x%0X\n", f_status);
                break;
            }

            printf("MHC_TRACE: MHC Session deleted successfully, session handle: 0x%X\n", f_session_handle);

            f_session_info.app_id = 0x01;
            f_session_info.app_pid = 0x20;
            f_session_info.media_connection = xconn;
            f_status = MHC_API_SESSION_CreateSession(f_client_handle, &f_session_handle, &f_session_info);

            if (f_status != MHC_API_STATUS_OK)
            {
                printf("MHC_ERROR: MHC Session creation failed with status: 0x%0X\n", f_status);
                break;
            }
            f_module_info_jpegpromo[0].module_id = module_id_1;
            f_module_info_jpegpromo[0].size.lsb = 0;
            f_module_info_jpegpromo[0].size.msb = 0;
            f_module_info_jpegpromo[0].block_size = 0;
            f_module_info_jpegpromo[0].total_timeout_in_ms = 1000000;
            f_module_info_jpegpromo[0].section_timeout_in_ms = 1000000;
            f_module_info_jpegpromo[0].storage_type = MHC_API_MODULE_STORAGE_TYPE_RAM;

            f_status = MHC_API_MODULE_OpenModule(f_session_handle, &f_module_handle_1, &f_module_info_jpegpromo[0]);

            if (f_status != MHC_API_STATUS_OK)
            {
                printf("MHC_ERROR: MHC Module1 creation failed with status: 0x%0X\n", f_status);
                break;
            }
            f_module_handle_1=0;

            f_module_info_jpegpromo[1].module_id = module_id_2;
            f_module_info_jpegpromo[1].size.lsb = 0;
            f_module_info_jpegpromo[1].size.msb = 0;
            f_module_info_jpegpromo[1].block_size = 0;
            f_module_info_jpegpromo[1].total_timeout_in_ms = 1000000;
            f_module_info_jpegpromo[1].section_timeout_in_ms = 1000000;
            f_module_info_jpegpromo[1].storage_type = MHC_API_MODULE_STORAGE_TYPE_RAM;

            f_status = MHC_API_MODULE_OpenModule(f_session_handle, &f_module_handle_2, &f_module_info_jpegpromo[1]);

            if (f_status != MHC_API_STATUS_OK)
            {
                printf("MHC_ERROR: MHC Module2 creation failed with status: 0x%0X\n", f_status);
                break;
            }
            f_module_handle_2 = 0;
        }
    } while(0);
}
void MHC_TEST_CreateClient()
{
    f_client_info.application_name[0] = 'B';
    f_client_info.application_name[1] = 'D';
    f_client_info.application_name[2] = 'L';
    f_client_info.application_name[3] = 0;
    f_client_info.listener = MHC_TEST_ClientListener;

    f_status = MHC_API_CLIENT_CreateClient(&f_client_info, &f_client_handle);

    if (f_status != MHC_API_STATUS_OK)
    {
        printf("MHC_ERROR: MHC Client creation failed with status: 0x%0X\n", f_status);
    }
    else
    {
        printf("MHC_TRACE: MHC Client created successfully, client handle: 0x%X\n", f_client_handle);
    }
}
void MHC_TEST_CreateClientGeneral(USHORT client_index)
{
    f_client_info.application_name[0] = 'B';
    f_client_info.application_name[1] = 'D';
    f_client_info.application_name[2] = 'L';
    f_client_info.application_name[3] = 0;
    f_client_info.listener = MHC_TEST_ClientListener;

    f_status = MHC_API_CLIENT_CreateClient(&f_client_info, &mhc_test_handle_array[client_index][0][0]);

    if (f_status != MHC_API_STATUS_OK)
    {
        printf("MHC_ERROR: MHC Client creation failed with status: 0x%0X\n", f_status);
    }
    else
    {
        printf("MHC_TRACE: MHC Client created successfully, client handle: 0x%X\n", mhc_test_handle_array[client_index][0][0]);
    }
}
void MHC_TEST_CreateSession(UBYTE app_id, USHORT PID, ULONG xconn)
{
    if (f_client_handle == 0)
    {
        printf("MHC_ERROR: MHC Client is not created\n");
    }
    else
    {
        f_session_info.app_id = app_id;
        f_session_info.app_pid = PID;
        f_session_info.max_open_files = 2;
        f_session_info.media_connection = xconn;

        f_status = MHC_API_SESSION_CreateSession(f_client_handle, &f_session_handle, &f_session_info);

        if (f_status != MHC_API_STATUS_OK)
        {
            printf("MHC_ERROR: MHC Session creation failed with status: 0x%0X\n", f_status);
        }
        else
        {
            printf("MHC_TRACE: MHC Session created successfully, session handle: 0x%X\n", f_session_handle);
        }
    }
}
void MHC_TEST_CreateSessionGeneral(
                                    USHORT session_index,
                                    USHORT PID,
                                    ULONG xconn,
                                    USHORT client_index
                                     )
{
    if (mhc_test_handle_array[client_index][0][0] == 0)
    {
        printf("MHC_ERROR: MHC Client is not created\n");
    }
    else
    {
        /* f_session_info.application_id =(UBYTE)(session_index); */
        f_session_info.app_id = f_mhc_appln_id++;
        f_session_info.app_pid = PID;
        f_session_info.max_open_files = 2;
        f_session_info.media_connection = xconn;
         printf("MHCTRACE File: %s Fund: %s() Line: %d Xconn:%d \n", __FILE__, __FUNCTION__, __LINE__, f_session_info.media_connection);
        f_status = MHC_API_SESSION_CreateSession(
                    mhc_test_handle_array[client_index][0][0],
                    &mhc_test_handle_array[client_index][session_index + 1][0],
                    &f_session_info);

        if (f_status != MHC_API_STATUS_OK)
        {
            printf("MHC_ERROR: MHC Session creation failed with status: 0x%0X\n", f_status);
        }
        else
        {
            printf("MHC_TRACE: MHC Session created successfully, session handle: 0x%X\n",
                mhc_test_handle_array[client_index][session_index + 1][0]);
        }
    }
}

void MHC_TEST_OpenModuleGeneral(
                USHORT module_index,
                USHORT client_index,
                USHORT session_index)
{
    if ((mhc_test_handle_array[client_index][0][0] == 0) ||
        (mhc_test_handle_array[client_index][session_index + 1][0] == 0))
    {
        printf("MHC_ERROR: MHC Client/Session is not created\n");
    }
    else
    {

        f_module_info.module_id = module_index;
        f_module_info.size.lsb = 0;
        f_module_info.size.msb = 0;
        f_module_info.block_size = 0;
        f_module_info.total_timeout_in_ms = 2;
        f_module_info.section_timeout_in_ms = 1000;
        f_module_info.storage_type = MHC_API_MODULE_STORAGE_TYPE_RAM;
        /*  f_module_info.storage_type = MHC_API_MODULE_STORAGE_TYPE_HDD;
             f_module_info.block_size = 27;
        strcpy((BYTE *)f_module_info.STORAGE.file_path,
                                (const BYTE*)"A:\\testfile.STR"); */

        f_status = MHC_API_MODULE_OpenModule(mhc_test_handle_array[client_index][session_index + 1][0],
                        &mhc_test_handle_array[client_index][session_index + 1][module_index + 1],
                        &f_module_info);

        if (f_status != MHC_API_STATUS_OK)
        {
            printf("MHC_ERROR: MHC Module creation failed with status: 0x%0X\n", f_status);
        }
        else
        {
            printf("MHC_TRACE: MHC Module created successfully, module handle: 0x%X\n", mhc_test_handle_array[client_index][session_index + 1][module_index + 1]);
        }
    }
}
void MHC_TEST_OpenModule(USHORT mod_id)
{
    if (f_client_handle == 0 || f_session_handle == 0)
    {
        printf("MHC_ERROR: MHC Client/Session is not created\n");
    }
    else
    {

        f_module_info.module_id = mod_id;
        f_module_info.size.lsb = 0;
        f_module_info.size.msb = 0;
        f_module_info.block_size = 2048;
        f_module_info.total_timeout_in_ms = 1000000;
        f_module_info.section_timeout_in_ms = 10;
#if 1
        f_module_info.storage_type = MHC_API_MODULE_STORAGE_TYPE_RAM;
#else
        f_module_info.storage_type = MHC_API_MODULE_STORAGE_TYPE_HDD;
        strcpy((BYTE *)f_module_info.storage.file_path,
                                (const BYTE*)"A:\\testfile.idx");
#endif
        f_status = MHC_API_MODULE_OpenModule(f_session_handle, &f_module_handle, &f_module_info);

        if (f_status != MHC_API_STATUS_OK)
        {
            printf("MHC_ERROR: MHC Module creation failed with status: 0x%0X\n", f_status);
        }
        else
        {
            printf("MHC_TRACE: MHC Module created successfully, module handle: 0x%X\n", f_module_handle);
        }
    }
}
void MHC_TEST_OpenModuleByname(void)
{
   /* UBYTE mod_name[5] = "BDL"; */
    UBYTE mod_name[15] = "index_object";


    if (f_client_handle == 0 || f_session_handle == 0)
    {
        printf("MHC_ERROR: MHC Client/Session is not created\n");
    }
    else
    {
        printf("Calling MHC_API_NM_OpenModuleByName \n");
        f_status = MHC_API_NM_OpenModuleByName(f_session_handle,mod_name, MHC_API_MODULE_STORAGE_TYPE_RAM ,NULL, &f_module_handle);

        if (f_status != MHC_API_STATUS_OK)
        {
            printf("MHC_ERROR: MHC Module creation failed with status: 0x%0X\n", f_status);
        }
        else
        {
            printf("MHC_TRACE: MHC Module created successfully, module handle: 0x%X\n", f_module_handle);
        }
    }
}
void MHC_TEST_OpenModuleByIndex(void)
{
   /* UBYTE mod_name[5] = "BDL"; */
    UBYTE mod_name[15] = "index_object";


    if (f_client_handle == 0 || f_session_handle == 0)
    {
        printf("MHC_ERROR: MHC Client/Session is not created\n");
    }
    else
    {
        printf("Calling MHC_API_NM_OpenModuleByIndex \n");
        f_status = MHC_API_NM_OpenModuleByIndex(f_session_handle,1, MHC_API_MODULE_STORAGE_TYPE_RAM ,NULL, &f_module_handle);

        if (f_status != MHC_API_STATUS_OK)
        {
            printf("MHC_ERROR: MHC Module creation failed with status: 0x%0X\n", f_status);
        }
        else
        {
            printf("MHC_TRACE: MHC Module created successfully, module handle: 0x%X\n", f_module_handle);
        }
    }
}
void MHC_TEST_GetMediaconnections(void)
{
    MHC_API_APPLICATION_INFO  app_info[2];
    UBYTE num_of_app_info = 2;
    UBYTE num_of_media_conn;

    if (f_client_handle == 0 )
    {
        printf("MHC_ERROR: MHC Client is not created\n");
    }
    else
    {
        printf("Calling MHC_API_CLIENT_GetMediaConnections \n");
        f_status = MHC_API_CLIENT_GetMediaConnections(f_client_handle, app_info, num_of_app_info, &num_of_media_conn);

        if (f_status != MHC_API_STATUS_OK)
        {
            printf("MHC_ERROR: MHC_API_CLIENT_GetMediaConnections failed with status: 0x%0X num_of_media_conn :%d \n", f_status,num_of_media_conn);
        }
        else
        {
            printf("MHC_TRACE: MHC_API_CLIENT_GetMediaConnections successfully, num_of_media_conn: %d\n", num_of_media_conn);
        }
    }
}
UBYTE g_file_buffer[79872];

void MHC_TEST_ClientListener (
                    MHC_API_HANDLE_TYPE handle_type,
                    MHC_API_HANDLE      handle,
                    MHC_API_EVENT       event,
                    MHC_API_TAG         payload )
{
    MHC_API_NM_MODULE_INFO  nm_module_info;
    MHC_API_MODULE_DATA   *                 new_module_data;
    UBYTE   *                               file_data;
    USHORT num_bytes;
    XI64    pfilesize,pfile_offset;
    SHORT   file_handle;
    UBYTE   sc_count;
    MHC_API_SC_INFO    sc_info;
    USHORT  object_length;
    UBYTE  sc_buffer[100];
    UBYTE  new_sc_buffer[100];
    USHORT  new_object_length;
    USHORT  module_count;


    ULONG data_index = 0;

    switch (handle_type)
    {
        case MHC_API_HANDLE_TYPE_CLIENT:

            switch(event)
            {
                case MHC_API_EVENT_CLIENT_APPLICATION_FOUND:
                {
                    MHC_API_APPLICATION_INFO *app_info = (MHC_API_APPLICATION_INFO *)payload;

                    printf("MHC TRACE: APPLICATION FOUND for media connection %d App Info: %d.%d.%d.%s\n", app_info->media_connection,
                        app_info->app_id,
                        app_info->app_block_size,
                        app_info->app_pid,
                        app_info->app_name);

                }
                    break;

                case MHC_API_EVENT_CLIENT_APPLICATION_NOT_FOUND:
                {
                    MHC_API_APPLICATION_INFO *app_info = (MHC_API_APPLICATION_INFO *)payload;

                    printf("MHC TRACE: APPLICATION NOT FOUND for media connection %d\n", app_info->media_connection);
                }
                    break;

                default:
                    printf("MHC_TRACE: CLIENT notification from MHC Handle: 0x%0X, Event: 0x%0X, Payload: 0x%0X\n", handle, event, payload);
                    break;
            }
            break;

        case MHC_API_HANDLE_TYPE_SESSION:

            switch(event)
            {
                case MHC_API_EVENT_SESSION_AC_ACQUIRED:
                {
                    printf("MHC TRACE: APPLICATION CONTAINER ACQUIRED MHC Handle: %d\n", handle);
                    f_status = MHC_API_SC_GetCount(f_session_handle, 0x0B, &sc_count);
                    if(MHC_API_STATUS_OK == f_status)
                    {
                        printf("MHC TRACE: No: of named_module_sc present: %d\n", sc_count);
                    }
                    else
                    {
                        printf("MHC TRACE: Failed to find named_module_sc \n" );
                    }
                    f_status = MHC_API_SC_GetInfo(f_session_handle, 0x0B, &sc_count,&sc_info);
                    if(MHC_API_STATUS_OK == f_status)
                    {
                        printf("MHC TRACE: sc_id: %d sc_length:%d \n", sc_info.id,sc_info.length);
                    }
                    else
                    {
                        printf("MHC TRACE: Failed to get sc info\n");
                    }
                    #if 0
                    f_status = MHC_API_SC_GetDataById(f_session_handle, sc_info.id, &sc_info.length, sc_buffer);
                    if(MHC_API_STATUS_OK == f_status)
                    {
                        printf("MHC TRACE: MHC_API_SC_GetDataById success \n");
                        for( data_index = 0; data_index <sc_info.length; data_index++)
                        {
                            printf(" 0x%02x", sc_buffer[data_index]);
                        }
                    }
                    else
                    {
                        printf("MHC TRACE:  MHC_API_SC_GetDataById Failed \n");
                    }
                    #else
                    f_status = MHC_API_SC_GetDataByType(f_session_handle, sc_info.type, &sc_info.length, sc_buffer);
                    if(MHC_API_STATUS_OK == f_status)
                    {
                        printf("MHC TRACE: MHC_API_SC_GetDataByType success \n");
                        for( data_index = 0; data_index <sc_info.length; data_index++)
                        {
                            printf(" 0x%02x", sc_buffer[data_index]);
                        }
                    }
                    else
                    {
                        printf("MHC TRACE:  MHC_API_SC_GetDataByType Failed \n");
                    }
                    #endif
                    f_status = MHC_API_ACBR_GetObjectLength(f_session_handle, sc_info.offset, MHC_API_BR_OBJECT_TYPE_ASCII_NULL_TERM,&object_length);
                    if(MHC_API_STATUS_OK == f_status)
                    {
                        printf("MHC TRACE: MHC_API_ACBR_GetObjectLength success object_length:%d \n",object_length);

                    }
                    else
                    {
                        printf("MHC TRACE:  MHC_API_ACBR_GetObjectLength Failed \n");
                    }

                    f_status = MHC_API_ACBR_GetObjectData(f_session_handle, 58, MHC_API_BR_OBJECT_TYPE_ASCII_NULL_TERM, 12, new_sc_buffer, &new_object_length);
                    if(MHC_API_STATUS_OK == f_status)
                    {
                        printf("MHC TRACE: MHC_API_ACBR_GetObjectData success object_data:%s object_length:%d \n",new_sc_buffer,new_object_length);

                    }
                    else
                    {
                        printf("MHC TRACE:  MHC_API_ACBR_GetObjectData Failed \n");
                    }
                    f_status = MHC_API_ACNM_GetModuleCount(f_session_handle, &module_count);
                    if(MHC_API_STATUS_OK == f_status)
                    {
                        printf("MHC TRACE: MHC_API_ACNM_GetModuleCount success module_count:%d \n",module_count);

                    }
                    else
                    {
                        printf("MHC TRACE:  MHC_API_ACNM_GetModuleCount Failed \n");
                    }
                    module_count = 3;
                    f_status = MHC_API_ACNM_GetModuleInfoByIndex(f_session_handle, 0, &module_count, &nm_module_info);
                    if(MHC_API_STATUS_OK == f_status)
                    {
                        printf("MHC TRACE: MHC_API_ACNM_GetModuleInfoByIndex success module_count:%d \n",module_count);
                        for( data_index = 0; data_index < module_count; data_index++)
                        {
                            printf(" %d \n", nm_module_info.id);
                            printf(" %s \n", nm_module_info.name);
                            printf(" %d \n", nm_module_info.section_period_in_ms);
                            printf(" %ld \n", nm_module_info.size.lsb);

                        }

                    }
                    else
                    {
                        printf("MHC TRACE:  MHC_API_ACNM_GetModuleInfoByIndex Failed \n");
                    }

                }
                    break;
                default:
                printf("MHC_TRACE: SESSION notification from MHC Handle: 0x%0X, Event: 0x%0X, Payload: 0x%0X\n", handle, event, payload);
                break;
            }
            break;
        case MHC_API_HANDLE_TYPE_MODULE:
            switch (event)
            {
                case MHC_API_EVENT_MODULE_OPENED:
                {


                    new_module_data = (MHC_API_MODULE_DATA *)payload;
                    printf("MHC_TRACE: MODULE notification from MHC->Data_ptr: 0x%X, Data Length: 0x%0X \n",new_module_data->data,new_module_data->data_length.lsb);

                    if(f_module_info.storage_type == MHC_API_MODULE_STORAGE_TYPE_HDD && 0)
                    {
                    if(MHC_XTVFS_OpenFile(
                        (BYTE * )f_module_info.storage.file_path,
                        (LONG * )f_module_info.block_size,
                        &file_handle) == MHC_API_STATUS_OK)
                    {
                        printf("MHC_TRACE: Open file successfully for [%s]\n", f_module_info.storage.file_path);

                        if ((num_bytes = XTVFS_Read(
                                            file_handle,
                                            (char *) g_file_buffer,
                                            (int) f_module_info.block_size)) != -1)
                        {
                            printf("\n***** Start of the data : num_bytes = %d block_size %u****\n", num_bytes, f_module_info.block_size);
/*
                            for( data_index = 0; data_index < f_module_info.block_size; data_index++)
                            {
                                printf(" 0x%02x", g_file_buffer[data_index]);
                            }
*/
                        }
                        else
                        {
                            printf("MHC_TRACE: Open file failed for [%s]\n", f_module_info.storage.file_path);
                        }
                     }
                     else
                     {
                        printf("MHC_TRACE: Open file failed for [%s]\n", f_module_info.storage.file_path);
                     }

                    }
                    #if 0
                    else if(f_module_info.storage_type == MHC_API_MODULE_STORAGE_TYPE_BFS)
                    {

                          file_handle = (LONG *)(m_fopen(f_module_info.storage.file_path,"rb+"));
                    if(file_handle != NULL)
                    {
                    printf("File Handle to read: %d\n",file_handle);

                        num_bytes = m_fread(g_file_buffer,
                                    (int) f_module_info.block_size,
                                        1,
                                    (MFILE *)file_handle);

                        if(num_bytes > 0)
                        {
                         printf("\n***** Start of the data : num_bytes = %d ****\n",num_bytes);

                            for( data_index = 0; data_index < f_module_info.block_size; data_index++)
                            {
                                printf(" 0x%02x", g_file_buffer[data_index]);
                            }

                        }

                     }

                    }
                    #endif
                    else if(f_module_info.storage_type == MHC_API_MODULE_STORAGE_TYPE_RAM)
                    {

                        printf("\n***** Start of the data ****\n");
                        for( data_index = 0; data_index < new_module_data->data_length.lsb; data_index++)
                        {
                            printf(" 0x%02x", new_module_data->data[data_index]);
                        }
                        printf("\n***** End of the data ****\n");

                    }

                    f_status = MHC_API_MODULE_CloseModule(f_module_handle);
                    if (f_status != MHC_API_STATUS_OK)
                    {
                        printf("MHC_ERROR: MHC_API_MODULE_CloseModule failed with status: 0x%0X\n", f_status);
                    }
                    else
                    {
                        printf("MHC_TRACE: MHC Module closed successfully \n");


                    }
                }
                break;
                case MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS:
                {
                    printf("MHC_TRACE: MODULE Closed notification from MHC Handle: 0x%0X, Event: 0x%0X, Payload: 0x%0X\n", handle, event, payload);
                    if(f_module_info.storage_type == MHC_API_MODULE_STORAGE_TYPE_HDD && 1)
                    {

                        XI64SetLong(&pfilesize, 0,(XULONG)f_module_info.size.lsb );
                        if(XTVFS_Open(
                            f_module_info.storage.file_path,
                            (XFS_MODE_RDWR | XFS_MODE_DFS),
                            &pfilesize,
                            &file_handle ) == XTVFS_SUCCEED)
                            {
                            printf("MHC_TRACE: Opened file again successfully for [%s] file_handle:%d\n", f_module_info.storage.file_path,file_handle);

                            if ((num_bytes = XTVFS_Read(
                                                file_handle,
                                                (char *) g_file_buffer,
                                                (int) f_module_info.block_size)) != -1)
                            {
                                printf("\n***** Start of the data : num_bytes = %d block_size %u****\n", num_bytes, f_module_info.block_size);

                                for( data_index = 0; data_index < f_module_info.block_size; data_index++)
                                {
                                    printf(" 0x%02x", g_file_buffer[data_index]);
                                }

                            }
                            XI64SetLong(&pfile_offset, 0,(XULONG)(f_module_info.block_size + 1) );

                            if (XTVFS_Seek(
                                    file_handle,
                                    &pfile_offset,
                                    XFS_SEEK_MODE_SET,
                                    NULL) == XTVFS_SUCCEED)
                            {
                                if ((num_bytes = XTVFS_Read(
                                                file_handle,
                                                (char *) g_file_buffer,
                                                (int) f_module_info.block_size)) != -1)
                                {
                                    printf("\n***** Start of the data : num_bytes = %d block_size %u****\n", num_bytes, f_module_info.block_size);

                                    for( data_index = 0; data_index < f_module_info.block_size; data_index++)
                                    {
                                        printf(" 0x%02x", g_file_buffer[data_index]);
                                    }
                                }
                            }

                         }
                         else
                         {
                            printf("MHC_TRACE: Open file failed for [%s]\n", f_module_info.storage.file_path);
                         }

                    }
                }
                break;
                default:
                    printf("MHC_TRACE: MODULE notification from MHC Handle: 0x%0X, Event: 0x%0X, Payload: 0x%0X\n", handle, event, payload);
                    break;

            }
            break;

        default:
            printf("MHC_ERROR: Received invalid notification from MHC Handle Type: 0x%0X, Handle: 0x%0X, Event: 0x%0X, Payload: 0x%0X\n",
                handle_type, handle, event, payload);
            break;
    }
}

void MHC_TEST_Func1(USHORT PID, ULONG xconn)
{
    MHC_TEST_CreateClient();
#if 0
    MHC_TEST_CreateSession(0, PID, xconn);
    MHC_TEST_OpenModule(0);
#else
    MHC_TEST_CreateSession(1, PID, xconn);
   /* MHC_TEST_OpenModule(0); */



#endif
}
void MHC_TEST_Destroy(void)
{
    printf(" Deleting the module for handle : 0x%0X \n",f_module_handle);
    MHC_API_MODULE_DeleteModule(f_module_handle);
    printf(" Deleting the session for handle : 0x%0X \n",f_session_handle);
    MHC_API_SESSION_DestroySession(f_session_handle);
    printf(" Deleting the client for handle : 0x%0X \n",f_client_handle);
    MHC_API_CLIENT_DestroyClient(f_client_handle);
}
void MHC_TEST_MonitorFunc(void)
{
    f_status = MHC_API_MODULE_MonitorModule(f_module_handle,true,NULL);
    if (f_status != MHC_API_STATUS_OK)
    {
        printf("MHC_ERROR: MHC_API_MODULE_MonitorModule failed with status: 0x%0X\n", f_status);
    }
    else
    {
     printf("MHC_TRACE:MHC_API_MODULE_MonitorModule successfull \n");
    }

}
void MHC_TEST_CreateFunc(USHORT PID, ULONG xconn)
{
    USHORT client_index = 0;
    USHORT session_index = 0;
    USHORT module_index = 0;

#if 1
    for(client_index = 0; client_index < 3; client_index++)
    {
        MHC_TEST_CreateClientGeneral(client_index);
        for(session_index = 0; session_index < 3; session_index++)
        {
            MHC_TEST_CreateSessionGeneral(session_index, PID, xconn,client_index);

            for(module_index = 0; module_index < 3; module_index++)
            {
                MHC_TEST_OpenModuleGeneral(module_index,client_index,session_index);
            }
        }

    }
#endif
#if 0
        MHC_TEST_CreateClientGeneral(client_index);
        for(session_index = 0; session_index < 3; session_index++)
        {
            MHC_TEST_CreateSessionGeneral(session_index, PID, xconn,client_index);
            for(module_index = 0; module_index < 3; module_index++)
            {
                MHC_TEST_OpenModuleGeneral(module_index,client_index,session_index);
            }
        }
#endif
}

void MHC_TEST_DestroyFunc(void)
{
    USHORT client_index = 0;
    USHORT session_index = 0;
    USHORT module_index = 0;

    for(client_index = 0; client_index < 3; client_index++)
    {

        for(session_index = 0; session_index < 3; session_index++)
        {

            for(module_index = 0; module_index < 3; module_index++)
            {
                f_status = MHC_API_MODULE_DeleteModule(
                    mhc_test_handle_array[client_index][session_index + 1][module_index + 1]);
                if (f_status != MHC_API_STATUS_OK)
                {
                    printf("MHC_ERROR: MHC Module deletion failed with status: 0x%0X\n", f_status);
                }
                else
                {
                    printf("MHC_TRACE: MODULE Deleted  Handle: 0x%0X\n", mhc_test_handle_array[client_index][session_index + 1][module_index + 1]);
                }


            }

            f_status = MHC_API_SESSION_DestroySession(
                mhc_test_handle_array[client_index][session_index + 1][0] );
            if (f_status != MHC_API_STATUS_OK)
            {
                printf("MHC_ERROR: MHC Session deletion failed with status: 0x%0X\n", f_status);
            }
            else
            {
                printf("MHC_TRACE: Session Deleted  Handle: 0x%0X\n", mhc_test_handle_array[client_index][session_index + 1][0]);
            }

        }
        f_status = MHC_API_CLIENT_DestroyClient(
            mhc_test_handle_array[client_index][0][0] );
        if (f_status != MHC_API_STATUS_OK)
        {
            printf("MHC_ERROR: MHC Client deletion failed with status: 0x%0X\n", f_status);
        }
        else
        {
            printf("MHC_TRACE: Client Deleted  Handle: 0x%0X\n", mhc_test_handle_array[client_index][0][0]);
        }

    }

}

