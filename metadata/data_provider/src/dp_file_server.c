/*****************************************************************************
*  Copyright(c) 2017  : Cisco Video Technologies India Pvt Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : DataProvider
*  Task/Module Name    :
*  File Name           : dp_file_server.c
*  Author              : IB-REF Users team
*  Originated          : 05-May-2017
*  Description         :
*
******************************************************************************/
#include "type.h"
#include "apitype.h"

#include "locator.h"

#include "dp_internal.h"

#include "httpserver.h"
#include "httpserver_api.h"
#include "dp_log.h"

#include "dp_file_server.h"
#include "dp_db_planner.h"

#ifdef ENABLE_POSTER_STORAGE_IN_XTVFS
#include "xstd.h"
#include "sam.h"
#include "dbengine_api.h"
#include "db_client_api.h"
#include "systemtime.h"
#include "systemlocator.h"
#include "apimdm.h"
#endif

#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* ENABLE_SAFEC_LIB_SUPPORT */



static HTTPSERVER_API_PBag_t    f_pbag = NULL;
static SYSTEM_STATUS    ConfigureHttpServer(void);
static SYSTEM_STATUS    ResetHttpServer(void);

#ifdef ENABLE_POSTER_STORAGE_IN_XTVFS

SYSTEM_STATUS DP_PrepareStatementOnTOCDB(void);

/*should we take it from config file*/
#define DP_MAX_SIMULTANEOUS_REQUESTS  10

typedef struct _DP_FILE_SERVER_REQUEST
{
    HTTPSERVER_API_Connection_t connection;
    char* response_data;
}DP_FILE_SERVER_REQUEST;

/*array to hold the incoming http requests */
DP_FILE_SERVER_REQUEST file_server_requests[DP_MAX_SIMULTANEOUS_REQUESTS];

DBENGINE_API_DbContext * f_dp_file_server_sql_db_context;
static DBENGINE_API_Stmt *      f_dp_file_server_select_by_hash_stmt;

/*statement to select the asset from enc_toc.db */
static char f_dp_file_server_select_by_hashkey[] = " SELECT asset_size, storage_path from enc_index "
                                                  " where hash_key=:A AND media_url=:B;";

static bool enc_toc_configured = FALSE;

/** Static Functions Declarations **/
static DP_FILE_SERVER_REQUEST* DP_FindRequestSlot(HTTPSERVER_API_Connection_t connection);


/**** Function Definitions ****/

/*****************************************************************************
*  Function Name : DP_ConfigureTOCDB
*****************************************************************************/
/*!
*  \brief         Opens ENC_TOC.DB and prepares statement on it.
*
*  \param[in]     sqlite_db_context
*
*  \return        Returns the status of the request.
*                 possible values are
*                 DP_API_STATUS_OK - Request executed successfully.
*                 DP_API_STATUS_NOT_OK - Unknown error occurred.
*
*****************************************************************************/
static SYSTEM_STATUS DP_ConfigureTOCDB(DBENGINE_API_DbContext ** sqlite_db_context)
{
    SYSTEM_STATUS      return_status = DP_API_STATUS_OK;
    SYSTEM_STATUS       db_status;
    char               db_file_name[POSTER_FILE_PATH_LEN] = {0};

    DP_DECLARE_FUNCTION("DP_ConfigureTOCDB");
    DP_LOG_FN_ENTRY();
  
    sprintf(
                (char *)db_file_name,
                "sam://%d//%s%s%s",
                MDM_SAM_ENC_CLIENT_ID,
                g_dp_configurations.enc_poster_prefix_path, 
                "\\",
                ENC_TOC_DB_NAME);  
    do
    {
        if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Open (
                                                            (const char*)db_file_name,
                                                            sqlite_db_context)))
        {
            DP_LOG_ERROR(("Open DB failed for filename: %s, dbstatus :0x%X",
                            db_file_name, db_status));

            return_status = DP_API_STATUS_NOT_OK;
            break;
        }

        if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                                                            *sqlite_db_context,
                                                            (char*)"PRAGMA journal_mode=OFF;",
                                                            NULL,
                                                            NULL,
                                                            NULL)))
        {
            DP_LOG_ERROR(("DBENGINE_API_Exec PRAGMA failed with db error: 0x%X", db_status));
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }

        if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                                                            *sqlite_db_context,
                                                            (char*)"PRAGMA cache_size=100;",
                                                            NULL,
                                                            NULL,
                                                            NULL)))
        {
            DP_LOG_ERROR(("PRAGMA cache_size set failed with db error: 0x%X", db_status));
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }

        if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                                                            *sqlite_db_context,
                                                            (char*)"PRAGMA synchronous=NORMAL",
                                                            NULL,
                                                            NULL,
                                                            NULL)))
        {
            DP_LOG_ERROR(("PRAGMA synchronous=NORMAL set failed with db error: 0x%X", db_status));
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }

        if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                                                            *sqlite_db_context,
                                                            "PRAGMA read_uncommitted=true;",
                                                            NULL,
                                                            NULL,
                                                            NULL)))
        {
            DP_LOG_ERROR(("PRAGMA read_uncommitted=true set failed with db error: 0x%X",db_status));
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }
         if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                                                            *sqlite_db_context,
                                                            "PRAGMA locking_mode=EXCLUSIVE;",
                                                            NULL,
                                                            NULL,
                                                            NULL)))
        {
            
            DP_LOG_ERROR(("PRAGMA locking_mode=EXCLUSIVE set failed with db error: 0x%X",db_status));            
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }

        if (DP_API_STATUS_OK != (db_status = DP_PrepareStatementOnTOCDB()))
        {
            DP_LOG_ERROR(("Prepare statement failed with db error: 0x%X",db_status));
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }

    } while(false);

    return (return_status);
}

/*****************************************************************************
*  Function Name : DP_PrepareStatementOnTOCDB
*****************************************************************************/
/*!
*  \brief         Prepares the select statement on ENC_TOC.DB to be executed later.
*
*  \param[in]
*
*  \return        Returns the status of the request.
*                 possible values are
*                 DP_API_STATUS_OK - Request executed successfully.
*                 DP_API_STATUS_NOT_OK - Unknown error occurred.
*
*****************************************************************************/
SYSTEM_STATUS DP_PrepareStatementOnTOCDB()
{
    SYSTEM_STATUS       db_status = DP_API_STATUS_OK;
    SYSTEM_STATUS       ret_status = DP_API_STATUS_OK;

    DP_DECLARE_FUNCTION(("DP_PrepareStatementOnTOCDB"));

    db_status = DBENGINE_API_Prepare(
                    f_dp_file_server_sql_db_context,
                    f_dp_file_server_select_by_hashkey,
                    -1,
                    &f_dp_file_server_select_by_hash_stmt,
                    NULL);

    DP_LOG_INFO1(("DBENGINE_API_Prepare for query: [%s]  prep hndl: 0x%X ",
                    f_dp_file_server_select_by_hashkey,
                    f_dp_file_server_select_by_hash_stmt));

    if (DBENGINE_API_STATUS_OK != db_status)
    {
       DP_LOG_ERROR(("Preparing statement failed [%d] ",
                    db_status));

        ret_status = DP_API_STATUS_NOT_OK;
    }

    return ret_status;
}

/*****************************************************************************
*  Function Name : DP_FetchFileParameters
*****************************************************************************/
/*!
*  \brief         Fetches the entry from ENC TOC DB and gives back the asked parameters.
*
*  \param[in]    poster_file_name: poster name for which the values are required
*  \param[out]   poster_url: the absolute path where the poster is stored.
*               poster_url_len: the length of the absolute url formed
*               poster_size: size of the poster file on disk
*
*  \return        Returns the status.
*****************************************************************************/
static SYSTEM_STATUS DP_FetchFileParameters(char* poster_file_name, char* poster_url, int* poster_url_len, int32_t* poster_size)
{
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    SYSTEM_STATUS ret_status = DP_API_STATUS_OK;
    char* poster_ptr = NULL;

    DP_DECLARE_FUNCTION("DP_FetchFileParameters");
    DP_LOG_FN_ENTRY();

    do
    {
        db_status = DBENGINE_API_BindInt(
                    f_dp_file_server_select_by_hash_stmt,
                    1,
                    (int)DP_UtilsGetHash(poster_file_name));

        if(DBENGINE_API_STATUS_OK != db_status)
        {
            DP_LOG_ERROR(("Binding integer %u at index %d failed. ",
                           DP_UtilsGetHash(poster_file_name),
                           1));

            ret_status = DP_API_STATUS_NOT_OK;
            break;
        }

        db_status = DBENGINE_API_BindText(
                        f_dp_file_server_select_by_hash_stmt,
                        2,
                        (char *)poster_file_name,
                        (int)strlen(poster_file_name));

        if(DBENGINE_API_STATUS_OK != db_status)
        {
            DP_LOG_ERROR(("Binding string %s at index %d failed. ",
                                poster_file_name,
                               2));

            ret_status = DP_API_STATUS_NOT_OK;
            break;
        }

        db_status = DBENGINE_API_Step(f_dp_file_server_select_by_hash_stmt);

        if (db_status == DBENGINE_API_STATUS_ROW)
        {
            (void)DBENGINE_API_ColumnInt(f_dp_file_server_select_by_hash_stmt, 0, poster_size);
            (void)DBENGINE_API_ColumnText(f_dp_file_server_select_by_hash_stmt, 1, (char **)&poster_ptr);
            (void)DBENGINE_API_ColumnBytes(f_dp_file_server_select_by_hash_stmt, 1, (int*)poster_url_len);

            memcpy(poster_url, poster_ptr, *poster_url_len);

            poster_url[*poster_url_len]= '\0';

            DP_LOG_INFO1(("Poster URL real path:[%s], len[%d], size[%d]",
                                poster_url,
                               *poster_url_len,
                                *poster_size));
        }
        else
        {
            DP_LOG_ERROR(("Matching row not found"));
            ret_status = DP_API_STATUS_NOT_OK;
            break;
        }

        (void)DBENGINE_API_Reset(f_dp_file_server_select_by_hash_stmt); /*reset don't finalise*/

    }while(0);


    if (DP_API_STATUS_OK != ret_status)
    {
        DP_LOG_ERROR(("Bind values Failed or matching rw not found"));
        (void)DBENGINE_API_Reset(f_dp_file_server_select_by_hash_stmt);
    }

    return ret_status;
}


/*****************************************************************************
*  Function Name : DP_FetchFile
*****************************************************************************/
/*!
*  \brief         Fetches the file from partition and returns back the data.
*
*  \param[in]    filename: poster name for which the data is needed
*  \param[out]   file_data: the file data.
*
*  \return        Returns the number of bytes read.
*****************************************************************************/
static int32_t DP_FetchFile(char* filename, char** file_data)
{
    int32_t bytes_read = 0;
    XLONG src_file_handle = SAM_INVALID_FILE_HANDLE;
    SAM_STATUS sam_status = SAM_ERROR;
    char poster_name[POSTER_FILE_PATH_LEN] = {0};
    char res[POSTER_FILE_PATH_LEN] = {0};
    char                  *sub_string = NULL;/*required for strstr_s*/
    int32_t poster_name_len = 0;
    int32_t poster_size = 0;
    char *read_data = NULL;
    char        *first_slash;    
    char        *last_slash;       
    XI64        file_size = {{0,0}};
    
    DP_DECLARE_FUNCTION(("DP_FetchFile"));

    if(EOK == strstr_s(
                filename,
                strlen(filename),
                PVR_EVENT_POSTER_FOLDER,
                DP_HTTP_ALIAS_NAME_LEN,
                &sub_string))
    {  
        /* Replace / slash with \ to get XTVFS file path */
        first_slash = strchr(sub_string,'/');
        last_slash= strrchr(sub_string,'/');        
        strncpy(res, first_slash, strlen(first_slash) - strlen(last_slash));                       
        sprintf(poster_name, "%s\\%s\\%s", PVR_EVENT_POSTER_FOLDER, res+1, last_slash+1 );
       
        sam_status = SAM_Open(MDM_SAM_ENC_CLIENT_ID, (XCHAR*)poster_name, SAM_MODE_READ, &file_size, &src_file_handle);

        if(src_file_handle != SAM_INVALID_FILE_HANDLE)
        {
            DP_LOG_INFO1(("FIle(%s) opened successfully",sub_string));
            sam_status =SAM_GetSize(MDM_SAM_ENC_CLIENT_ID, src_file_handle,&file_size);
            if(sam_status == SAM_OK )
            {
                
                read_data = DP_Malloc(file_size.DontUseIt[0]);

                if(read_data)
                {
                    sam_status = SAM_Read(MDM_SAM_ENC_CLIENT_ID, src_file_handle, (XCHAR*)read_data, file_size.DontUseIt[0], (XLONG*)&bytes_read);
                }

                if(sam_status == SAM_OK )
                {
                    DP_LOG_INFO1(("FIle(%s) read successfully; number of bytes[%d]",sub_string, bytes_read));

                    *file_data = read_data;
                }
                }
            SAM_Close(MDM_SAM_ENC_CLIENT_ID, src_file_handle);
        }
        else
        {
            DP_LOG_INFO1(("File opened failed"));
        }           
        
    }    /*retrieve actual poster name*/
   else if(EOK != strstr_s(
                filename,
                strlen(filename),
                g_dp_configurations.http_server_config.alias,
                DP_HTTP_ALIAS_NAME_LEN,
                &sub_string))
    {
        DP_LOG_INFO1(("FIle(%s) Could not find the alias substring[%s]",filename, g_dp_configurations.http_server_config.alias));
    }
    else
    {
        sub_string += strlen(g_dp_configurations.http_server_config.alias);

        if(sub_string)
        {
           if(DP_API_STATUS_OK == DP_FetchFileParameters(sub_string, poster_name, &poster_name_len, &poster_size))
           {
                sam_status = SAM_Open(MDM_SAM_ENC_CLIENT_ID, (XCHAR*)poster_name, SAM_MODE_READ, 0, &src_file_handle);

                if(src_file_handle != SAM_INVALID_FILE_HANDLE)
                {
                    DP_LOG_INFO1(("FIle(%s) opened successfully",sub_string));

                    read_data = DP_Malloc(poster_size);

                    if(read_data)
                    {
                        sam_status = SAM_Read(MDM_SAM_ENC_CLIENT_ID, src_file_handle, (XCHAR*)read_data, poster_size, (XLONG*)&bytes_read);
                    }

                    if(sam_status == SAM_OK && (bytes_read == poster_size))
                    {
                        DP_LOG_INFO1(("FIle(%s) read successfully; number of bytes[%d]",sub_string, bytes_read));

                        *file_data = read_data;
                    }

                    SAM_Close(MDM_SAM_ENC_CLIENT_ID, src_file_handle);
                }
                else
                {
                    DP_LOG_INFO1(("File opened failed"));
                }
            }
        }
    }

    return bytes_read;
}

/*****************************************************************************
*  Function Name : DP_AllocateRequestSlot
*****************************************************************************/
/*!
*  \brief         Allocates the slot for file request to be served.
*
*  \param[in]    connection: HTTP connection on which the request is received
*  \param[out]   req_slot: the slot pointer whihc is allocated.
*
*  \return        Returns the status.
*****************************************************************************/
static SYSTEM_STATUS DP_AllocateRequestSlot(HTTPSERVER_API_Connection_t connection, DP_FILE_SERVER_REQUEST** req_slot)
{
    uint32_t slot_indx = 0;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    for(; slot_indx < DP_MAX_SIMULTANEOUS_REQUESTS; slot_indx++)
    {
        if(file_server_requests[slot_indx].connection == NULL)
        {
            file_server_requests[slot_indx].connection = connection;

            *req_slot = &file_server_requests[slot_indx];

            status = DP_API_STATUS_OK;

            break;
        }
    }

    return status;
}


/*****************************************************************************
*  Function Name : DP_FreeRequestSlot
*****************************************************************************/
/*!
*  \brief         Frees the request slot
*
*  \param[in]    connection: HTTP connection for which the slot is to be freed
*
*
*  \return        None.
*****************************************************************************/
static void DP_FreeRequestSlot(HTTPSERVER_API_Connection_t connection)
{
    DP_FILE_SERVER_REQUEST* req = NULL;

    req = DP_FindRequestSlot(connection);

    if(req)
    {
        req->connection = NULL;

        if(req->response_data)
        {
            DP_Free(req->response_data);
            req->response_data = NULL;
        }
    }
}

/*****************************************************************************
*  Function Name : DP_FindRequestSlot
*****************************************************************************/
/*!
*  \brief         Finds the request slot corresponding to the connection
*
*  \param[in]    connection: HTTP connection for which the slot is to be retrieved
*
*
*  \return        slot .
*****************************************************************************/
static DP_FILE_SERVER_REQUEST* DP_FindRequestSlot(HTTPSERVER_API_Connection_t connection)
{
    uint32_t slot_indx = 0;

    for(; slot_indx < DP_MAX_SIMULTANEOUS_REQUESTS; slot_indx++)
    {
        if(file_server_requests[slot_indx].connection == connection)
        {
            return &file_server_requests[slot_indx];
        }
    }

    return NULL;
}


/*****************************************************************************
*  Function Name : DP_FileServer_Callback
*****************************************************************************/
/*!
*  \brief         Processes the HTTP server callbacks received on the connection
*
*  \param[in]    connection: HTTP connection for which the slot is to be retrieved
*               cb_status: the callback typoe recieved form the server
*
*  \return        None
*****************************************************************************/
static void DP_FileServer_Callback(
                             HTTPSERVER_API_Connection_t connection,
                             HTTPSERVER_API_CB_STATUS_t cb_status,
                             HTTPSERVER_API_UserData_t user_data)
{
    char *file_data = NULL;
    char uri[MAX_URI_LEN]={0};
    int uri_len = MAX_URI_LEN;
    uint32_t response_code;
    int32_t bytes_read=0;
    DP_FILE_SERVER_REQUEST* req_slot = NULL;

    DP_DECLARE_FUNCTION(("DP_FileServer_Callback"));

    DP_LOG_INFO1(("DP_FileServer_Callback(%u, %p)",cb_status, connection));

    switch (cb_status)
    {
        case HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED:

            HTTPSERVER_API_GetUri(connection, uri, (size_t*)&uri_len);

            DP_LOG_INFO1(("HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED filename:[%s] time[%lu]", uri, OSTimeGet()));

            if(enc_toc_configured == FALSE)
            {
                if(DP_API_STATUS_OK != (DP_ConfigureTOCDB(&f_dp_file_server_sql_db_context)))
                {
                    DP_LOG_ERROR(("DP_ConfigureTOCDB failed"));
                }
                else
                {

                    DP_LOG_INFO1(("DP_ConfigureTOCDB Success"));
                    enc_toc_configured = TRUE;
                }
            }

            if(enc_toc_configured == TRUE)
            {
                if(DP_AllocateRequestSlot(connection, &req_slot) == DP_API_STATUS_OK)
                {
                    bytes_read = DP_FetchFile(uri, &req_slot->response_data);

                    file_data = req_slot->response_data;

                    if(bytes_read)
                    {
                        response_code = 200;
                    }
                    else
                    {
                        DP_FreeRequestSlot(connection);
                        response_code = 501;
                    }
                }
                else
                {
                    response_code = 501;
                }
                DP_LOG_INFO1(("Request served filename:[%s] response code[%d] time[%lu] ", uri, response_code, OSTimeGet()));
            }
            else
            {
                /*This condition happens when Hard disk is not connected and a Poster URL is requested,
                 * No error was sent to QML, as a result no default poster was shown.*/
                response_code = 503;
            }
            HTTPSERVER_API_SendBody(connection, (uint8_t*)file_data, bytes_read, response_code);
            break;

        case HTTPSERVER_API_CB_STATUS_RESPONSE_SENT:
            DP_LOG_INFO1(("DP_FileServer_Callback-HTTPSERVER_API_CB_STATUS_RESPONSE_SENT"));

            DP_FreeRequestSlot(connection);

            break;

        case HTTPSERVER_API_CB_STATUS_ERROR:
            DP_LOG_INFO1(("DP_FileServer_Callback-HTTPSERVER_API_CB_STATUS_ERROR"));

            DP_FreeRequestSlot(connection);

            break;

        default:
            DP_LOG_WARN(("My_HTTPSERVER_Callback-default"));
            break;
    }

}



/******************************************************************************
*  Function Name : ConfigureHttpServer
******************************************************************************/
/*!
*  \brief         This function will configure HTTP web-server to create alias for the file.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        DP_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
static SYSTEM_STATUS ConfigureHttpServer(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    char uri[MAX_URI_LEN] = {0};

    DP_DECLARE_FUNCTION(("ConfigureHttpServer"));
    DP_LOG_FN_ENTRY();

    sprintf(uri, "%s%s", g_dp_configurations.http_server_config.alias, "/*");

    /* Initialise the library */
    if (HTTPSERVER_API_STATUS_OK != HTTPSERVER_API_Init())
    {
        DP_LOG_ERROR(("HTTPSERVER_API_Init ERROR"));
    }
    /* Create f_pbag */
    else if (HTTPSERVER_API_STATUS_OK != HTTPSERVER_API_PBAG_Create(&f_pbag))
    {
        DP_LOG_ERROR(("HTTPSERVER_API_PBAG_Create Error"));
    }
    else if (HTTPSERVER_API_STATUS_OK != HTTPSERVER_API_PBAG_SetParam_IpAddr(f_pbag, g_dp_configurations.http_server_config.ip_address))
    {
        DP_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr Error"));
    }
    else if (HTTPSERVER_API_STATUS_OK != HTTPSERVER_API_PBAG_SetParam_Port(f_pbag, g_dp_configurations.http_server_config.port_number))
    {
        DP_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port Error"));
    }
    else if (HTTPSERVER_API_STATUS_OK != HTTPSERVER_API_PBAG_SetParam_Uri(f_pbag, uri))
    {
        DP_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri Error"));
    }
    /*to fetch the files from XTVFS partition, need to provide our own callback*/
    else if (HTTPSERVER_API_STATUS_OK != HTTPSERVER_API_PBAG_SetParam_UriCb(f_pbag, DP_FileServer_Callback))
    {
        DP_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb Error"));
    }
    /* Register f_pbag */
    else if (HTTPSERVER_API_STATUS_OK != HTTPSERVER_API_Register_Uri_CB(f_pbag))
    {
        DP_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB Error"));
    }
    else
    {
        status = DP_API_STATUS_OK;
        DP_LOG_INFO1(("DP Files Hosted from '%s' as '%s' and accessible from http://%s:%lu",
            g_dp_configurations.http_server_config.abs_path,
            g_dp_configurations.http_server_config.alias,
            g_dp_configurations.http_server_config.ip_address,
            g_dp_configurations.http_server_config.port_number));
    }

    if ((DP_API_STATUS_OK != status) && (f_pbag != NULL))
    {
        DP_LOG_ERROR(("Failed status[%d]", status));

        HTTPSERVER_API_PBAG_Destroy(f_pbag);
        f_pbag = NULL;
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

#else




/******************************************************************************
*  Function Name : ConfigureHttpServer
******************************************************************************/
/*!
*  \brief         This function will configure HTTP web-server to create alias.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        DP_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
static SYSTEM_STATUS ConfigureHttpServer(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DP_DECLARE_FUNCTION(("ResetHttpServer"));
    DP_LOG_FN_ENTRY();

    /* Initialise the library */
    if (HTTPSERVER_API_STATUS_OK != HTTPSERVER_API_Init())
    {
        DP_LOG_ERROR(("HTTPSERVER_API_Init ERROR"));
    }
    /* Create f_pbag */
    else if (HTTPSERVER_API_STATUS_OK != HTTPSERVER_API_PBAG_Create(&f_pbag))
    {
        DP_LOG_ERROR(("HTTPSERVER_API_PBAG_Create Error"));
    }
    /* Fill f_pbag. */
    else if (HTTPSERVER_API_STATUS_OK != HTTPSERVER_API_PBAG_SetParam_Alias(f_pbag, g_dp_configurations.http_server_config.alias))
    {
        DP_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Alias Error"));
    }
    else if (HTTPSERVER_API_STATUS_OK != HTTPSERVER_API_PBAG_SetParam_Path_to_Alias(f_pbag, g_dp_configurations.http_server_config.abs_path))
    {
        DP_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Path_to_Alias Error"));
    }
    else if (HTTPSERVER_API_STATUS_OK != HTTPSERVER_API_PBAG_SetParam_IpAddr(f_pbag, g_dp_configurations.http_server_config.ip_address))
    {
        DP_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr Error"));
    }
    else if (HTTPSERVER_API_STATUS_OK != HTTPSERVER_API_PBAG_SetParam_Port(f_pbag, g_dp_configurations.http_server_config.port_number))
    {
        DP_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port Error"));
    }
    /* Register f_pbag */
    else if (HTTPSERVER_API_STATUS_OK != HTTPSERVER_API_Register_Uri_CB(f_pbag))
    {
        DP_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB Error"));
    }
    else
    {
        status = DP_API_STATUS_OK;
        DP_LOG_INFO1(("DP Files Hosted from '%s' as '%s' and accessible from http://%s:%lu",
            g_dp_configurations.http_server_config.abs_path,
            g_dp_configurations.http_server_config.alias,
            g_dp_configurations.http_server_config.ip_address,
            g_dp_configurations.http_server_config.port_number));
    }

    if ((DP_API_STATUS_OK != status) && (f_pbag != NULL))
    {
        DP_LOG_ERROR(("Failed status[%d]", status));

        HTTPSERVER_API_PBAG_Destroy(f_pbag);
        f_pbag = NULL;
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

#endif

/******************************************************************************
*  Function Name : ResetHttpServer
******************************************************************************/
/*!
*  \brief         This function will remove alias set for file server.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        DP_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
static SYSTEM_STATUS ResetHttpServer(void)
{
    SYSTEM_STATUS status = HTTPSERVER_API_STATUS_OK;

    DP_DECLARE_FUNCTION(("ResetHttpServer"));
    DP_LOG_FN_ENTRY();

    if (f_pbag)
    {
        status = HTTPSERVER_API_Unregister_Uri_CB(f_pbag);
        status |= HTTPSERVER_API_PBAG_Destroy(f_pbag);
        status |= HTTPSERVER_API_Term();
        f_pbag = NULL;
    }

    status = (HTTPSERVER_API_STATUS_OK != status) ? DP_API_STATUS_NOT_OK : DP_API_STATUS_OK;

    DP_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
*  Function Name : DP_StartFileServer
******************************************************************************/
/*!
*  \brief         This function will start the file server.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        DP_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
SYSTEM_STATUS DP_StartFileServer(void)
{
    SYSTEM_STATUS  status = DP_API_STATUS_NOT_OK;

    DP_DECLARE_FUNCTION(("DP_StartFileServer"));
    DP_LOG_FN_ENTRY();

    if (g_dp_configurations.http_server_config.valid)
    {
        status = ConfigureHttpServer();
    }
    else
    {
        DP_LOG_WARN(("DP File Server Configuration is Unavailable/Improper."));
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
*  Function Name : DP_StopFileServer
******************************************************************************/
/*!
*  \brief         This function will stop the file server.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        DP_API_STATUS_OK - successful
*                 DP_API_STATUS_NOT_OK - failure
******************************************************************************/
SYSTEM_STATUS DP_StopFileServer(void)
{
    SYSTEM_STATUS  status = DP_API_STATUS_NOT_OK;

    DP_DECLARE_FUNCTION(("DP_StopFileServer"));
    DP_LOG_FN_ENTRY();

    status = ResetHttpServer();

    DP_LOG_FN_EXIT(status);
    return status;
}

