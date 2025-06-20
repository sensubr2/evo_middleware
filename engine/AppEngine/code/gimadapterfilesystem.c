/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  GirgitManager                                       *
*  Task/Module Name    :  gimadpaterfilesystem                                *
*  File Name           :  gimadapterfilesystem.c                              *
*  Author              :  Venkata G                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:           $$Author:                   $$Date:                 $ *
*                                                                             *
*******************************************************************************/

#include <string.h>
#ifdef FEATURE_GIRGIT_MANAGER
#include "gimtypes.h"
#include "gimutil.h"
#include "apitype.h"
#include "xtv1_037.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apisienq.h"
#include "apiofs.h"
#include "apievent.h"
#include "apiinit.h"
#include "apixdbg.h"
#include "apicagen.h"
#include "device.h"
#include "apimodem.h"
#include "apisvm.h"
#include "apicontext.h"
#include "appmgr.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"
#ifdef FEATURE_MHC_SUPPORT
#include "apimhc.h"
#endif
/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "appbase.h"
#include "data2ird.h"
#include "transportstream.h"
#include "istorage.h"
#include "parental.h"
#include "videoguard.h"
#include "dvbsim.h"
#include "stream.h"
#include "favourites.h"
#include "networksearch.h"
#include "onsim.h"
#include "gimadapter.h"
#include "girgitmanageradapter.h"
#include "appevent.h"

#if (defined _DEBUG  || defined WIN32)
	#define GiM_DBG(params)  GiM_FILESYSTEM_DBG(params)
#else
	#define GiM_DBG(params)
#endif

/* GiM File list contains file's opened and file requested for open*/
static GiM_FILE_LIST_ENTRY *f_gim_file_list = NULL;
#ifdef FEATURE_MHC_SUPPORT
#ifdef FEATURE_GIRGIT_MANAGER 
static BOOLEAN wait_for_serv_state = FALSE;
#endif
#endif
/******************************************************************************
*                               Static Function Prototypes                    *
*******************************************************************************/

static GiM_STATUS OFS_OpenFile(_in_ UBYTE*             file_url,
                                 _in_ UBYTE*          open_mode,
                                 _in_ ULONG file_size,
                                 _in_ ULONG              user_handle,
                                 _in_ fpFileHandler      file_handler,
                                 _out_ GiM_TAG*          file_handle);

static GiM_STATUS OFS_CloseFile(GiM_TAG file_handle);

static GiM_STATUS
        AddtoFileList(_in_ UBYTE*             file_url,
                      _in_ GiM_TAG            file_handle,
                      _in_ BOOLEAN            is_open,
                      _in_ ULONG              user_handle,
                      _in_ fpFileHandler      file_handler);

static GiM_STATUS Notify_Open(GiM_TAG file_handle, GiM_STATUS notify_status,
                                UBYTE *file_data, ULONG file_size);

static GiM_STATUS Notify_Delete(GiM_TAG file_handle, GiM_STATUS notify_status);

static GiM_FILE_LIST_ENTRY*
                GetFileEntryFromFileHandle(_in_ GiM_TAG file_handle);

#ifdef FEATURE_MHC_SUPPORT
/* Client Info */
typedef struct _GiM_MHC_CLIENT_INFO
{
    ULONG client_handle;
    ULONG session_handle;
    ULONG session_state;
    GiM_MHC_APP_INFO app_info;
}GiM_MHC_CLIENT_INFO;

typedef struct _GiM_MHC_MODULES_INFO
{
    ULONG num_of_files;
    MHC_API_NM_MODULE_INFO *module_info; 
}GiM_MHC_MODULES_INFO;

typedef struct _GiM_MHC_CLIENT_MEMORY
{
    ULONG memory_size;
    UBYTE *memory;
} GiM_MHC_CLIENT_MEMORY;

typedef enum _GiM_MHC_SESSION_STATE
{
    GiM_MHC_SESSION_STATE_NOT_INIT = 0,
    GiM_MHC_SESSION_STATE_STARTED,
    GiM_MHC_SESSION_STATE_SUSPEND,
    GiM_MHC_SESSION_STATE_RESUMING,
    GiM_MHC_SESSION_STATE_RUNNING
} GiM_MHC_SESSION_STATE;

static GiM_MHC_CLIENT_INFO f_gim_mhc_client_info={0};

static GiM_MHC_MODULES_INFO f_gim_mhc_modules_info = {0};

static GiM_STATUS CreateClient(_in_ UBYTE *app_name);

static GiM_STATUS CreateSession(_in_ ULONG client_handle,  _in_ UBYTE app_id,
                                                    _in_ USHORT root_pid,_in_ USHORT max_open_files);

static GiM_STATUS ResumeSession(void);

static GiM_STATUS
    MHC_OpenFile(_in_ UBYTE*            file_url,
                        _in_ ULONG session_handle,
                       _in_ ULONG             user_handle,
                       _in_ fpFileHandler     file_handler,
                       _out_ GiM_TAG*         file_handle);

static GiM_STATUS MHC_CloseFile(GiM_TAG file_handle);

static void Mhclistner(ULONG client_id, MHC_API_HANDLE_TYPE handle_type,
                     MHC_API_HANDLE file_handle, MHC_API_EVENT event,
                     MHC_API_TAG payload);

static void ClientListner(ULONG client_id, MHC_API_HANDLE file_handle,
                    MHC_API_EVENT event, MHC_API_TAG payload);

static void SessionListner(ULONG client_id, MHC_API_HANDLE file_handle,
                    MHC_API_EVENT event, MHC_API_TAG payload);

static void ModuleListner(ULONG client_id, MHC_API_HANDLE file_handle,
                    MHC_API_EVENT event, MHC_API_TAG payload);
#endif

/******************************************************************************
*                               External Functions                            *
*******************************************************************************/
/* NONE */

/******************************************************************************
*                               Internal Functions                            *
*******************************************************************************/

/******************************************************************************
* Function: GIM_FILESYSTEM_OpenFile                                           *
*                                                                             *
* Description: Places a request to open the file specified in file_url and    *
*   returns an identifer for the request.File Open status(success/Failure) is *
*   notified via the callbck function registered along with this request.     *
*                                                                             *
* Returns: GiM_ASYNCHRONOUS -- File requested Succeesfully                    *
*          GiM_ERROR -- Unable to place a requset for file Open.              *
*                       (Ex: Invalid Url,Invalid Callbak func...etc)          *
*                                                                             *
* Parameters: _in_ UBYTE*             file_url                                *
*             _in_ OPEN_MODE          open_mode                               *
*             _in_ ULONG              user_handle                             *
*             _in_out_ GiM_FILE_INFO *file_info                               *
*             _out_ GiM_TAG*          file_handle                             *
*                                                                             *
******************************************************************************/
GiM_STATUS
    GIM_FILESYSTEM_OpenFile(_in_ UBYTE*             file_url,
                            _in_ UBYTE*          open_mode,
                            _in_ ULONG          file_size,
                            _in_ ULONG              user_handle,
                            _in_ fpFileHandler      file_handler,
                            _out_ GiM_TAG*          file_handle)
{
    GiM_STATUS      status      = GiM_ERROR;
    E_DATA_SOURCE  data_source = DATA_SOURCE_LAST;

    GiM_ENTRY_DBG(("GIM_FILESYSTEM_OpenFile"));

    if((NULL == file_url) || (NULL == file_handle) || (NULL == file_handler))
    {
        GiM_DBG(("GIM_FILESYSTEM_OpenFile : Invalid args"));
        status = GiM_INVALID_ARG;
    }
    else
    {
        GiM_DBG(("GIM_FILESYSTEM_OpenFile : file_url = %s \t user_handle= 0x%x",
                                            file_url,user_handle));

        GIM_FILESYSTEM_GetDataSource(file_url,&data_source);
#ifdef FEATURE_MHC_SUPPORT
        if(data_source == DATA_SOURCE_MHC)
        {
             status = MHC_OpenFile(file_url, f_gim_mhc_client_info.session_handle,user_handle, file_handler, file_handle);
        }
        else
#endif
        {
            status = OFS_OpenFile(file_url, open_mode,file_size,user_handle, file_handler, file_handle);
        }
        GiM_DBG(("GIM_FILESYSTEM_OpenFile: OpenFile : status =%d \t"
                        "file_handle=0x%x \t data_source = 0x%x",status,*file_handle,data_source));
    }

    GiM_EXIT_DBG(("GIM_FILESYSTEM_OpenFile"));

    return status;
}

/******************************************************************************
* Function: GIM_FILESYSTEM_CloseFile                                          *
*                                                                             *
* Description: Closes the file with the specified file_handle.                *
*   File must be opened by this module for successful closing of file.        *
*                                                                             *
* Returns: None                                                               *
*                                                                             *
* Parameters: _in_ GiM_TAG file_handle                                        *
*                                                                             *
*******************************************************************************/
void
    GIM_FILESYSTEM_CloseFile(_in_ GiM_TAG file_handle)
{
    GiM_FILE_LIST_ENTRY *current    = f_gim_file_list;

    GiM_FILE_LIST_ENTRY *prev       = NULL;
#ifdef FEATURE_MHC_SUPPORT
    E_DATA_SOURCE  data_source = DATA_SOURCE_LAST;
#endif
    GiM_ENTRY_DBG(("GIM_FILESYSTEM_CloseFile"));

    GiM_DBG(("GIM_FILESYSTEM_CloseFile : file_handle =0x%x",file_handle));

    /* Remove this listener from our list */
    while (current != NULL)
    {
        if(current->file_handle == file_handle)
        {
            if(current == f_gim_file_list)
            {
                /* reset the list of the head */
                f_gim_file_list = current->next;
            }
            else
            {
                /* re link the list around this node that will be removed */
                prev->next = current->next;
            }

            /* The close code may be called from the finalizer before the file
                    has been acquired. In this case the file handle is not yet valid.*/

            if(current->is_open == TRUE)
            {
#ifdef FEATURE_MHC_SUPPORT
                GIM_FILESYSTEM_GetDataSource(current->file_url,&data_source);

                if(data_source == DATA_SOURCE_MHC)
                {
                    MHC_CloseFile(file_handle);
                }
                else
#endif
                {
                    OFS_CloseFile(current->file_handle);
                }
            }
            GiM_DBG(("GIM_FILESYSTEM_CloseFile : Closing File file_handle =0x%x \t"
                        "file_url=%s",current->file_handle,current->file_url));

            GiM_Free((void**)&(current->file_url));

            GiM_Free((void**)&current);

            break;  /* from while */
        }

        prev    = current;

        current = current->next;
    }

    GiM_EXIT_DBG(("GIM_FILESYSTEM_CloseFile"));
}


/******************************************************************************
* Function: GIM_FILESYSTEM_CancelFileRequests                                           *
*                                                                             *
* Description: Cancels all the file requests places by the user having given user_handle    *
*                                                                             *
* Returns:                                       *
*                                                                             *
* Parameters:  _in_ ULONG              user_handle                             *
*                                                                             *
******************************************************************************/
void
    GIM_FILESYSTEM_CancelFileRequests(_in_ ULONG user_handle)
{
    GiM_FILE_LIST_ENTRY* file_entry = NULL;
    GiM_FILE_LIST_ENTRY* prev_file_entry = NULL;
    GiM_FILE_LIST_ENTRY* temp_file_entry = NULL;

    file_entry = f_gim_file_list;
    while(file_entry != NULL)
    {
        if(file_entry->user_handle == user_handle)
        {
            if(file_entry == f_gim_file_list)
            {
                f_gim_file_list = file_entry->next;
            }
            else if(prev_file_entry != NULL)
            {
                prev_file_entry->next = file_entry->next;
            }

            temp_file_entry = file_entry;
            file_entry = file_entry->next;

            /*Delete this file entry from the list*/
            if(temp_file_entry->file_url != NULL)
            {
                GiM_Free((void*)(temp_file_entry->file_url));
            }
            GiM_Free((void*)(temp_file_entry));
        }
        else
        {
            prev_file_entry = file_entry;
            file_entry = file_entry->next;
        }
    }

}


/******************************************************************************
* Function: GIM_FILESYSTEM_WriteFile                                          *
*                                                                             *
* Description: write data  to the FFS file specified in file_handle           *
*                                                                             *
* Returns: GiM_OK    -- File write Succeesfully                               *
*          GiM_ERROR -- Unable to write to file                               *
*                                                                             *
* Parameters:   file_handle             handle to open file                   *
*               offset                  position to write                     *
*               data                    data to write                         *
*               size                    size of data to write                 *
*                                                                             *
******************************************************************************/
GiM_STATUS GIM_FILESYSTEM_WriteFile(_in_ ULONG file_handle, _in_ ULONG offset, _in_ UBYTE *data, _in_ ULONG size)
{
    GiM_STATUS            status      = GiM_ERROR;
    STATUS             ofs_status  = ERR_OFS_INVALID_PARAMETER;
    GiM_FILE_LIST_ENTRY  *file_entry = NULL;
    ULONG byte_written = 0;
    MW_LONG64 poffset;


    GiM_ENTRY_DBG(("GIM_FILESYSTEM_WriteFile"));

    if (NULL == data)
    {
        GiM_DBG(("GIM_FILESYSTEM_WriteFile : Invalid arguments"));
        status = GiM_INVALID_ARG;
    }
    else if (NULL == (file_entry = GetFileEntryFromFileHandle(file_handle)))
    {
        GiM_DBG(("GIM_FILESYSTEM_WriteFile : file handle for FFS write not valid"));
        status = GiM_INVALID_ARG;
    }
    else
    {
        poffset.data[0] = offset;
        if(OK != (ofs_status = APIOfsObjectSeek(file_entry->file_handle,OFS_SEEK_SET,&poffset)))
        {
            GiM_DBG(("GIM_FILESYSTEM_WriteFile : APIOfsObjectSeek failed"));
        }
        else if (OK == (ofs_status = APIOfsObjectWriteData(file_entry->file_handle, data, size, TRUE,&byte_written)))
        {
            GiM_DBG(("GIM_FILESYSTEM_WriteFile : APIOfsObjectWriteData status OK "));
            status = GiM_OK;
        }
        else
        {
            GiM_DBG(("GIM_FILESYSTEM_WriteFile : APIOfsObjectWriteData failed status 0x%x ", ofs_status));
            status = GiM_ERROR;
        }

        GiM_DBG(("GIM_FILESYSTEM_WriteFile : status =%d ",status));
    }


    GiM_EXIT_DBG(("GIM_FILESYSTEM_WriteFile"));

    return status;
}

GiM_STATUS GIM_FILESYSTEM_RemoveFile_Sync(_in_ UBYTE *file_url)
{
    GiM_STATUS      status      = GiM_ERROR;
    STATUS       ofs_status  = ERR_OFS_INVALID_PARAMETER;

    GiM_ENTRY_DBG(("GIM_FILESYSTEM_RemoveFile_Sync"));

    if (NULL == file_url)
    {
        GiM_DBG(("GIM_FILESYSTEM_RemoveFile_Sync : Invalid arguments"));
        status = GiM_INVALID_ARG;
    }
    else
    {
       ofs_status = APIOfsObjectRemove(file_url);
        
       if ((ofs_status == OK) || (ofs_status == ERR_OFS_OBJECT_NOT_FOUND))
       {
           GiM_DBG(("GIM_FILESYSTEM_RemoveFile_Sync : APIOfsObjectRemove status OK "));
           status = GiM_OK;
       }
       else
       {
           GiM_DBG(("GIM_FILESYSTEM_RemoveFile_Sync : APIOfsObjectRemove failed status 0x%x ", ofs_status));
           status = GiM_ERROR;
       }

    }
    GiM_EXIT_DBG(("GIM_FILESYSTEM_RemoveFile_Sync"));

    return status;
}
/******************************************************************************
* Function: GIM_FILESYSTEM_RemoveFile                                             *
*                                                                             *
* Description: Remove the file                                                *
*                                                                             *
* Returns: GiM_OK    -- File removed Succeesfully                             *
*          GiM_ERROR -- Unable to remove file.                                *
*                                                                             *
* Parameters:  file_url  file to remove                                       *
*                                                                             *
******************************************************************************/
GiM_STATUS GIM_FILESYSTEM_RemoveFile(_in_ UBYTE *file_url, _in_ ULONG user_handle,
                                     _in_ fpFileHandler  file_handler,
                                     _out_ GiM_TAG*  file_handle)
{
    GiM_STATUS      status      = GiM_ERROR;
    STATUS       ofs_status  = ERR_OFS_INVALID_PARAMETER;

    GiM_ENTRY_DBG(("GIM_FILESYSTEM_RemoveFile"));

    if ((NULL == file_url) || (NULL == file_handler)  || (NULL == file_handle))
    {
        GiM_DBG(("GIM_FILESYSTEM_RemoveFile : Invalid arguments"));
        status = GiM_INVALID_ARG;
    }
    else
    {
        *file_handle = GiMUtil_GenerateHandle();

        status = AddtoFileList(file_url,*file_handle,FALSE,user_handle,file_handler);

        GiM_DBG(("FLASHFile_Open : AddtoFileList : status =%d \t file_url =%s"
           " \t file_handle =0x%x \t user_handle =0x%x \t open_callback =0x%x",
                      status,file_url,*file_handle,user_handle,file_handler));

        ofs_status = APIOfsObjectRemove(file_url);

        if ((ofs_status == OK) || (ofs_status == ERR_OFS_OBJECT_NOT_FOUND))
        {
            GiM_DBG(("GIM_FILESYSTEM_RemoveFile : APIOfsObjectRemove status OK "));
            status = Notify_Delete(*file_handle, GiM_OK);
        }
        else
        {
            GiM_DBG(("GIM_FILESYSTEM_RemoveFile : APIOfsObjectRemove failed status 0x%x ", ofs_status));
            status = Notify_Delete(*file_handle, GiM_ERROR);
        }

        GiM_DBG(("GIM_FILESYSTEM_RemoveFile : status =%d",status));
    }

    GiM_EXIT_DBG(("GIM_FILESYSTEM_RemoveFile"));

    return status;
}

/******************************************************************************
* Function: GIM_FILESYSTEM_makeFileURLfromFileName                            *
*                                                                             *
* Description: makes a URL from file name and storage type                    *
*                                                                             *
* Returns: GiM_OK    -- File URL created Success                              *
*          GiM_ERROR -- Unable to create file url                             *
*                                                                             *
* Parameters:  data_source  storage type                                      *
*              file_name    name of the file with string termination          *
*         _out_ file_url    mem allocated string (file_name_len + 10 bytes)   *                                                             *
*                                                                             *
******************************************************************************/
GiM_STATUS GIM_FILESYSTEM_makeFileURLfromFileName(_in_ E_DATA_SOURCE data_source,
                                                  _in_ UBYTE *file_name,
                                                  _out_ UBYTE *file_url)
{
    GiM_STATUS status = GiM_OK;
    UBYTE      data_type[10] = {0};

    GiM_ENTRY_DBG(("GIM_FILESYSTEM_makeFileURLfromFileName"));

    if ((NULL == file_name) || (NULL == file_url))
    {
        GiM_DBG(("GIM_FILESYSTEM_makeFileURLfromFileName : Invalid arguments"));
        status = GiM_INVALID_ARG;
    }
    else
    {
        switch (data_source)
        {
            case DATA_SOURCE_FLASH:
                status |= GiM_StrCpy(data_type, (const UBYTE*)"file:/");
                break;
            case DATA_SOURCE_DSMCC:
                status |= GiM_StrCpy(data_type, (const UBYTE*)"dsmcc://");
                break;
            case DATA_SOURCE_FFS:
                status |= GiM_StrCpy(data_type, (const UBYTE*)"ffs://");
                break;
            case DATA_SOURCE_HDD:
                status |= GiM_StrCpy(data_type, (const UBYTE*)"hdd://");
                break;
            default:
                status = GiM_ERROR;
                break;
        }

        status |= GiM_StrCpy(file_url, data_type);
        status |= GiM_StrCat(file_url, file_name);

    }

    GiM_DBG(("GIM_FILESYSTEM_makeFileURLfromFileName : status = 0x%x", status));

    GiM_EXIT_DBG(("GIM_FILESYSTEM_makeFileURLfromFileName"));


    return status;
}



/******************************************************************************
* Function: FILESYSTEM_Handler                                                *
*                                                                             *
* Description: Handles the file open notifications for the files opened by    *
*   this module and notifies the file open status using the callback          *
*   registered with the request.                                              *
*                                                                             *
* Returns:  GiM_OK  -- If Event is intended for the file requested by GiM     *
*           GiM_ERROR -- If Event is not for the file requested by GiM        *
*                                                                             *
* Parameters: _in_ ULONG event (GiM_EV_FILE_ACQUIRED/GiM_EV_FILE_NOT_ACQUIRED)*
*             _in_ void *payload                                              *
*                                                                             *
*******************************************************************************/
STATUS
    FILESYSTEM_Handler(_in_ ULONG event, _in_ void *payload)
{
    STATUS                      status      = STATUS_CONTINUE;

    GiM_FILE_LIST_ENTRY             *file_entry = NULL;

    GiM_PL_OFS_OBJECT_ACQUIRED      *oa_payload = NULL;

    GiM_PL_OFS_OBJECT_NOT_ACQUIRED  *ona_payload = NULL;

    GiM_ENTRY_DBG(("FILESYSTEM_Handler"));

    GiM_DBG(("FILESYSTEM_Handler : event=0x%x \t payload=0x%x",event,payload));

    if(payload != NULL)
    {
        switch(event)
        {
            case EV_OFS_OBJECT_ACQUIRED:
            {
                oa_payload = (GiM_PL_OFS_OBJECT_ACQUIRED *)payload;

                GiM_DBG(("FILESYSTEM_Handler : GiM_EV_OFS_OBJECT_ACQUIRED :"
                                   "object_tag =0x%x",oa_payload->object_tag));

                file_entry = GetFileEntryFromFileHandle(oa_payload->object_tag);

                if(file_entry != NULL)
                {
                    file_entry->file_data = oa_payload->obj_ptr;

                    file_entry->file_size = oa_payload->object_size;

                    GiM_DBG(("FILESYSTEM_Handler : file_url=%s\tfile_data=0x%x"
                                "\t file_size=%d \t fpOpenCbk =0x%x",
                                                    file_entry->file_url,
                                                    file_entry->file_data,
                                                    file_entry->file_size,
                                                    file_entry->fpOpenCbk));



                    file_entry->fpOpenCbk(NOTIFICATION_FILE,
                                            file_entry->user_handle,
                                            (ULONG) file_entry);

                    if(file_entry->is_archive == FALSE)
                    {
                        GIM_FILESYSTEM_CloseFile(file_entry->file_handle);
                    }
                    status = OK;
                }
                else
                {
                    GiM_DBG(("FILESYSTEM_Handler :Not requested by GiM"));
                }
            }
            break;

            case EV_OFS_OBJECT_NOT_ACQUIRED:
            {
                ona_payload = (GiM_PL_OFS_OBJECT_NOT_ACQUIRED *)payload;

                GiM_DBG(("FILESYSTEM_Handler : GiM_EV_OFS_OBJECT_NOT_ACQUIRED :"
                                  "object_tag =0x%x",ona_payload->object_tag));

                file_entry = GetFileEntryFromFileHandle(ona_payload->object_tag);

                if(file_entry != NULL)
                {
                    GiM_DBG(("FILESYSTEM_Handler : file_url=%s\tfile_data=0x%x"
                                "\t file_size=%d \t fpOpenCbk =0x%x",
                                                    file_entry->file_url,
                                                    file_entry->file_data,
                                                    file_entry->file_size,
                                                    file_entry->fpOpenCbk));

                    file_entry->fpOpenCbk(NOTIFICATION_FILE,
                                            file_entry->user_handle,
                                            (ULONG) file_entry);
                    GIM_FILESYSTEM_CloseFile(file_entry->file_handle);

                    status = OK;
                }
                else
                {
                   GiM_DBG(("FILESYSTEM_Handler : Not requested by GiM"));
                }
            }
            break;

            default:

                GiM_DBG(("FILESYSTEM_Handler : Unhandled Event[0x%x]",event));

                break;
        }
    }

    GiM_DBG(("FILESYSTEM_Handler : status = 0x%x",status));

    GiM_EXIT_DBG(("FILESYSTEM_Handler"));

    return status;
}

/******************************************************************************
* Function: GIM_FILESYSTEM_GetDataSource                                          *
*                                                                             *
* Description: Gets the Data Source(E_DATA_SOURCE) for the specified file_url *
*                                                                             *
* Returns:  GiM_OK -- Valid file_url                                          *
*           GiM_ERROR -- Invalid file_url. Not able to find data source       *
*                                                                             *
* Parameters: _in_ UBYTE* file_url                                            *
*             _out_ E_DATA_SOURCE* data_source                                *
*                                                                             *
*******************************************************************************/
GiM_STATUS
    GIM_FILESYSTEM_GetDataSource(_in_ UBYTE* file_url,
                             _out_ E_DATA_SOURCE* data_source)
{
    GiM_STATUS  status          = GiM_ERROR;

    UBYTE       length          = 0;

    UBYTE       *temp_file_url  = NULL;

    BOOLEAN     same            = FALSE;

    UBYTE       location[GiM_MAX_FILE_NAME_LENGTH] ={0};

    GiM_ENTRY_DBG(("GIM_FILESYSTEM_GetDataSource"));

    if(file_url != NULL && data_source != NULL)
    {
        GiM_DBG(("GIM_FILESYSTEM_GetDataSource : file_url =%s",file_url));

        *data_source = DATA_SOURCE_LAST;

        status =  GiM_StrChr((const UBYTE*)file_url, '/',&temp_file_url);

        if(status == GiM_OK)
        {
            length = temp_file_url - file_url;

            status = GiM_StrnCpy((UBYTE*)(&location), (const UBYTE*)file_url, length);

            location[length-1] = '\0';

            if((GiM_StrCmp(location,(const UBYTE*)"dsmcc",&same) == GiM_OK) && (same == TRUE))
            {
                *data_source = DATA_SOURCE_DSMCC;
            }
            else if((GiM_StrCmp(location,(const UBYTE*)"http",&same) == GiM_OK) && (same == TRUE))
            {
                *data_source = DATA_SOURCE_IP;
            }
            else if((GiM_StrCmp(location,(const UBYTE*)"file",&same) == GiM_OK) && (same == TRUE))
            {
                *data_source = DATA_SOURCE_FLASH;
            }
            else if((GiM_StrCmp(location,(const UBYTE*)"archive",&same) == GiM_OK) && (same == TRUE))
            {
                *data_source = DATA_SOURCE_ARCHIVE;
            }
            else if((GiM_StrCmp(location,(const UBYTE*)"ffs",&same) == GiM_OK) && (same == TRUE))
            {
                *data_source = DATA_SOURCE_FFS;
            }
            else if((GiM_StrCmp(location,(const UBYTE*)"hdd",&same) == GiM_OK) && (same == TRUE))
            {
                *data_source = DATA_SOURCE_HDD;
            }
            else if((GiM_StrCmp(location,(const UBYTE*)"mhc",&same) == GiM_OK) && (same == TRUE))
            {
                *data_source = DATA_SOURCE_MHC;
            }
            else
            {
                status = GiM_ERROR;
            }
        }

        GiM_DBG(("GIM_FILESYSTEM_GetDataSource : status = %d \t data_source =%d",
                                                        status,*data_source));
    }

    GiM_EXIT_DBG(("GIM_FILESYSTEM_GetDataSource"));

    return status;
}


/******************************************************************************
* Function: GIM_FILESYSTEM_OpenFile_Sync                                      *
*                                                                             *
* Description: Reads the file specified by file_path synchronously, 		  *
* 			   and populates file_data and file_size.						  * 	
*                                                                             *
* Returns:  GiM_OK -- Able to open the file and read the file contents 		  *
*           GiM_ERROR -- Error in opening / reading the file       			  *
*                                                                             *
*******************************************************************************/
GiM_STATUS GIM_FILESYSTEM_OpenFile_Sync(_in_ const UBYTE *file_path, _in_ UBYTE* file_open_mode,
                            _out_ UBYTE** file_data, _in_out_ ULONG *file_size,_out_ GiM_TAG *objtag)
{
    OFS_OBJECT_ATTRIBUTES attributes = {{{0}}};
    GiM_STATUS status = GiM_ERROR;
    STATUS ofs_status = ERROR;
    BOOLEAN is_write = FALSE;
    E_DATA_SOURCE data_source;
    GiM_ENTRY_DBG(("GIM_FILESYSTEM_OpenFile_Sync"));
    GiM_DBG(("GIM_FILESYSTEM_OpenFile_Sync :: file_path:%s, file_open_mode:%d", file_path, file_open_mode));

    if ((file_path != NULL) && (objtag != NULL) && (file_data != NULL) && (file_size != NULL) && (file_open_mode!= NULL))
    {
        GIM_FILESYSTEM_GetDataSource((UBYTE*)file_path,&data_source);
        if(data_source == DATA_SOURCE_FLASH)
        {
            ofs_status = APIOfsObjectOpenSync(file_path, file_open_mode, file_data, file_size, objtag);
            if (ofs_status == OK)
            {
                status = AddtoFileList((UBYTE*)file_path,*objtag,TRUE,0, NULL);
                if(GiM_OK != status)
                {
                    (void)OFS_CloseFile(objtag);
                }
            }
        }
        else if(data_source == DATA_SOURCE_FFS) 
        {
            ofs_status = APIOfsObjectOpen(file_path, file_open_mode, *file_size, objtag);

            GiM_DBG(("GIM_FILESYSTEM_OpenFile_Sync : APIOfsObjectOpen : file_name[%s] ofs_status[%d] objtag[0x%x] open_mode[%s]",
                                        file_path, ofs_status, *objtag, file_open_mode));
            if (ofs_status == OK)
            {            
                status = AddtoFileList((UBYTE*)file_path,*objtag,TRUE,0, NULL);
                if(GiM_OK != status)
                {
                    (void)OFS_CloseFile(objtag);
                }
                else
                {
                    status = GiM_StrCmp(file_open_mode,(const UBYTE*)"w",&is_write);
                    if((status == GiM_OK) && (is_write == FALSE)) 
                    {
                        ofs_status = APIOfsGetObjectAttributes((UBYTE *)file_path, &attributes);
                        if (ofs_status == OK)
                        {
                            *file_size = attributes.object_size.data[0];
                            GiM_DBG(("GIM_FILESYSTEM_OpenFile_Sync: file_size[%d]", *file_size));
                            if (GiM_OK != (status = GiM_Malloc(*file_size, (void**)file_data)))
                            {
                                GiM_DBG(("GIM_FILESYSTEM_OpenFile_Sync : Failed GiM_Malloc 0x%x", status));
                                status = GiM_ERROR;
                            }
                            else if (OK != (status = APIOfsObjectReadData(*objtag,*file_data,*file_size,TRUE,file_size)))
                            {
                                GiM_DBG(("GIM_FILESYSTEM_OpenFile_Sync : Failed APIOfsObjectReadData 0x%x", status));
                                GiM_Free((void**)file_data);
                                status = GiM_ERROR;
                            }                
                        }
                        else
                        {
                            status = GiM_ERROR;
                            GiM_ERROR_DBG(("GIM_FILESYSTEM_OpenFile_Sync : APIOfsGetObjectAttributes : size[0x%x] ofs_status[%d]",
                                                attributes.object_size.data[0], ofs_status));
                        }
                    }
                    if(status == GiM_ERROR){
                        GIM_FILESYSTEM_CloseFile(*objtag);
                    }
                }
            }
            else
            {
                status = GiM_ERROR;
                GiM_ERROR_DBG(("GIM_FILESYSTEM_OpenFile_Sync : File Open Failed"));
            }
        }
        else 
        {
            status = GiM_ERROR;
            GiM_ERROR_DBG(("GIM_FILESYSTEM_OpenFile_Sync : Sync Open Not Supported fir data Source %d",data_source));
        }
    }
    else
    {
        status = GiM_ERROR;
        GiM_ERROR_DBG(("GIM_FILESYSTEM_OpenFile_Sync : Invalid Input Params "));
    }

    GiM_DBG(("GIM_FILESYSTEM_OpenFile_Sync : status[%d] file_size[0x%x] objtag[0x%x]", status, *file_size, objtag));
    GiM_EXIT_DBG(("GIM_FILESYSTEM_OpenFile_Sync"));
    return status;
}



/*****************************************************************************
*                               Static Functions                             *
*****************************************************************************/

/* Add the file entry to the opened file list */
static GiM_STATUS AddtoFileList(_in_ UBYTE*             file_url,
                                _in_ GiM_TAG            file_handle,
                                _in_ BOOLEAN            is_open,
                                _in_ ULONG              user_handle,
                                _in_ fpFileHandler      fpOpenCbk)
{
    GiM_FILE_LIST_ENTRY *file_entry = NULL;
    GiM_STATUS          status      = GiM_ERROR;
    USHORT              url_size    = 0;

    status = GiM_Malloc(sizeof(GiM_FILE_LIST_ENTRY),(void**)&file_entry);

    if(status == GiM_OK)
    {
        file_entry->file_handle     = file_handle;

        file_entry->is_open = is_open;

        file_entry->is_archive = FALSE;

        file_entry->user_handle   = user_handle;

        file_entry->fpOpenCbk     = fpOpenCbk;

        file_entry->file_data       = NULL;

        file_entry->file_size       = 0;

        status  = GiM_StrLen(file_url,&url_size);

        status |= GiM_Malloc((url_size + 1),(void**)&(file_entry->file_url));

        if(status == GiM_OK)
        {
            status = GiM_StrCpy((UBYTE*)(file_entry->file_url), (const UBYTE*)file_url);

            file_entry->next    = f_gim_file_list;

            f_gim_file_list     = file_entry;
        }
        else
        {
           GiM_Free((void**)&file_entry);
        }
    }

    return status;
}

/* Get the file entry from the file list corresponding to the specified file handle */
/* Check the file_handle is generated by this module */
static GiM_FILE_LIST_ENTRY*
    GetFileEntryFromFileHandle(_in_ GiM_TAG file_handle)
{
    GiM_FILE_LIST_ENTRY     *file_entry = f_gim_file_list;

    /* Find the linked list entry that relates to this file */
    while(file_entry != NULL)
    {
        if (file_entry->file_handle == file_handle)
        {
            break;  /* from while */
        }

        file_entry = file_entry->next;
    }

    return file_entry;
}


/*****************************************************************************
*                               Adapter Functions To Port                    *
*****************************************************************************/

/* Open File from DSMCC */
static GiM_STATUS
    OFS_OpenFile(_in_ UBYTE*            file_url,
                       _in_ UBYTE*         open_mode,
                        _in_ ULONG file_size,
                       _in_ ULONG             user_handle,
                       _in_ fpFileHandler     file_handler,
                       _out_ GiM_TAG*         file_handle)
{
    GiM_STATUS  status = GiM_ERROR;
    OFS_OBJECT_ATTRIBUTES attributes;
    E_DATA_SOURCE   data_source = DATA_SOURCE_LAST;
    UBYTE                   *file_data = NULL;
    BOOLEAN     is_same = FALSE;
    GiM_ENTRY_DBG(("OFS_OpenFile"));

    *file_handle = GiM_INVALID_HANDLE;

    if (OK != (status = APIOfsObjectOpen(file_url, open_mode, file_size, file_handle)))
    {
        GiM_DBG(("OFS_OpenFile : GiM_OpenObject : Failed status =%d \t file_handle =0x%x",
           status,*file_handle));

        *file_handle = GiMUtil_GenerateHandle();
        AddtoFileList(file_url,*file_handle,FALSE,user_handle, file_handler);
    }
    else
    {
        GiM_DBG(("OFS_OpenFile : GiM_OpenObject : status =%d \t file_handle =0x%x",status,*file_handle));

        status = AddtoFileList(file_url,*file_handle,TRUE,user_handle, file_handler);

        GiM_DBG(("OFS_OpenFile : AddtoFileList : status =%d \t file_url =%s"
          "\file_handle =0x%x \t user_handle =0x%x \t open_callback =0x%x",
            status,file_url,*file_handle,user_handle,file_handler));

        status = GiM_StrCmp(open_mode,(const UBYTE*)"w",&is_same);

        if ((status == GiM_OK) && (is_same == TRUE))
        {
           /* No need to read file */
           status = Notify_Open(*file_handle, GiM_OK,NULL, 0);
        }
        else
        {
            status = GIM_FILESYSTEM_GetDataSource(file_url,&data_source);

            if(status == GiM_OK)
            {
                switch(data_source)
                {
                    case DATA_SOURCE_FFS:
                    case DATA_SOURCE_HDD:
                        if (GiM_OK == (status = APIOfsGetObjectAttributes(file_url,&attributes)))
                        {
                            file_size = attributes.object_size.data[0];
                            GiM_DBG(("OFS_OpenFile: file_size[%d]", file_size));
                            if (GiM_OK != (status = GiM_Malloc(file_size, (void**)&file_data)))
                            {
                                GiM_DBG(("FFS_OpenFile : Failed GiM_Malloc 0x%x", status));
                                status = GiM_ERROR;
                            }
                            else if (OK != (status = APIOfsObjectReadData(*file_handle,file_data,file_size,TRUE,&file_size)))
                            {
                                GiM_DBG(("APIOfsObjectReadData : Failed APIOfsObjectReadData 0x%x", status));
                                GiM_Free((void**)&file_data);
                                status = GiM_ERROR;
                            }
                            else
                            {
                                status = Notify_Open(*file_handle, GiM_OK,file_data, file_size);
                            }
                        }
                        else
                        {
                            status = GiM_ERROR;
                        }
                        break;

                    case DATA_SOURCE_FLASH:
                    case DATA_SOURCE_DSMCC:
                    case DATA_SOURCE_IP:
                    case DATA_SOURCE_ARCHIVE:
                        status = GiM_ASYNCHRONOUS;
                        break;

                    default:
                        break;
                }
                GiM_DBG(("OFS_OpenFile : file_url =%s \t user_handle =0x%x \t open_callback =0x%x",
                            file_url, user_handle, file_handler));
            }
        }
    }

    if(status  != GiM_ASYNCHRONOUS)
    {
         status = Notify_Open(*file_handle, GiM_ERROR,NULL, 0);
    }

    GiM_EXIT_DBG(("OFS_OpenFile"));
    return status;
}

static GiM_STATUS OFS_CloseFile(GiM_TAG file_handle)
{
    GiM_STATUS  status  = GiM_ERROR;
    GiM_ENTRY_DBG(("OFS_CloseFile"));

    if(APIOfsObjectClose(file_handle) == OK)
    {
        status = GiM_OK;
    }

    GiM_EXIT_DBG(("OFS_CloseFile"));
    return status;
}

static GiM_STATUS Notify_Open(GiM_TAG file_handle, GiM_STATUS notify_status,
                                UBYTE *file_data, ULONG file_size)
{
    GiM_PL_OFS_OBJECT_ACQUIRED          oa_payload   = {0};
    GiM_PL_OFS_OBJECT_NOT_ACQUIRED  ona_payload = {0};
    GiM_STATUS status = GiM_ERROR;

    if (GiM_OK != notify_status)
    {
        ona_payload.object_tag  = file_handle;
        ona_payload.status      = notify_status;

        GiM_DBG(("Notify_Open : GiM_SendSelfEvent:GiM_EV_OFS_OBJECT_NOT_ACQUIRED"
                 " object_tag =0x%x \t status =%d",ona_payload.object_tag,
                                                        ona_payload.status));

        status = GiM_SendSelfEvent(GiM_EV_FILE_NOT_ACQUIRED,
                                 &ona_payload,
                                 sizeof(GiM_PL_OFS_OBJECT_NOT_ACQUIRED));
    }
    else
    {
        oa_payload.object_tag   = file_handle;
        oa_payload.obj_ptr        = file_data;
        oa_payload.object_size  =  file_size;

        GiM_DBG(("Notify_Open : GiM_SendSelfEvent : GiM_EV_OFS_OBJECT_ACQUIRED :"
                         "object_tag =0x%x \t obj_ptr =0x%x \t object_size =%d",
                        oa_payload.object_tag,oa_payload.obj_ptr,
                        oa_payload.object_size));

        status = GiM_SendSelfEvent(GiM_EV_FILE_ACQUIRED,
                                   &oa_payload,
                                   sizeof(GiM_PL_OFS_OBJECT_ACQUIRED));

    }

    if  (GiM_OK == status)
    {
        status = GiM_ASYNCHRONOUS;
    }
    else
    {
        GiM_DBG(("Notify_Open : GiM_POST_SELF_EVENT : status = %d",status));
        status = GiM_ERROR;
    }

    return status;
}

static GiM_STATUS Notify_Delete(GiM_TAG file_handle, GiM_STATUS notify_status)
{
    GiM_PL_OFS_OBJECT_ACQUIRED          oa_payload   = {0};
    GiM_STATUS status = GiM_ERROR;

    if (GiM_OK == notify_status)
    {
        oa_payload.object_tag   = file_handle;
        oa_payload.obj_ptr      = NULL;
        oa_payload.object_size  = GiM_OK;

        GiM_DBG(("Notify_Open : GiM_SendSelfEvent : GiM_EV_OFS_OBJECT_ACQUIRED :"
                         "object_tag =0x%x \t obj_ptr =0x%x \t object_size =%d",
                        oa_payload.object_tag,oa_payload.obj_ptr,
                        oa_payload.object_size));

        status = GiM_SendSelfEvent(GiM_EV_FILE_ACQUIRED,
                                   &oa_payload,
                                   sizeof(GiM_PL_OFS_OBJECT_ACQUIRED));

    }
    else
    {
        oa_payload.object_tag   = file_handle;
        oa_payload.obj_ptr      = NULL;
        oa_payload.object_size  = GiM_ERROR;

        GiM_DBG(("Notify_Open : GiM_SendSelfEvent : GiM_EV_OFS_OBJECT_ACQUIRED :"
                         "object_tag =0x%x \t obj_ptr =0x%x \t object_size =%d",
                        oa_payload.object_tag,oa_payload.obj_ptr,
                        oa_payload.object_size));

        status = GiM_SendSelfEvent(GiM_EV_FILE_ACQUIRED,
                                   &oa_payload,
                                   sizeof(GiM_PL_OFS_OBJECT_ACQUIRED));

    }

    if  (GiM_OK == status)
    {
        status = GiM_ASYNCHRONOUS;
    }
    else
    {
        GiM_DBG(("Notify_Open : GiM_POST_SELF_EVENT : status = %d",status));
        status = GiM_ERROR;
    }

    return status;
}

BOOLEAN GIM_FILESYSTEM_isArchive(_in_ GiM_TAG file_handle)
{
    STATUS status = ERROR;
    BOOLEAN isArchive = FALSE;
    OFS_OBJ_PROPERTY obj_property = { 0, {{0}} };

    obj_property.type = OFS_OBJECT_IS_ARCHIVE;
    status = APIOfsGetObjectProperty( file_handle, &obj_property);
    if((OK == status) && (obj_property.property.ofs_archive_obj_prop.is_archive))
    {
        isArchive = TRUE;
    }
   return isArchive;
}

GiM_STATUS GIM_FILESYSTEM_getArchiveFileRoot(_in_ GiM_TAG file_handle, _out_ UBYTE *file_root)
{
    GiM_STATUS status = GiM_ERROR;
    OFS_ARCHIVE_INFO_REQUEST ofs_archive_info_req = {0, 0, 0, 0};
    OFS_ARCHIVE_INFORMATION archive_obj_info = {0, 0, 0, 0, 0, {0}, NULL};

    if(file_root != NULL)
    {
        ofs_archive_info_req.object_tag = file_handle;
        if (OK == APIOfsGetArchiveInformation(&ofs_archive_info_req, &archive_obj_info))
        {
            status |= GiM_MemCpy(file_root,archive_obj_info.root_locator_url,sizeof(archive_obj_info.root_locator_url));
            status = GiM_StrCat(file_root,(const UBYTE*)"/");
        }
    }

    return status;
}

GiM_STATUS GIM_FILESYSTEM_getNumberOfFilesInArchive(_in_ GiM_TAG file_handle, ULONG *num_of_files)
{
    GiM_STATUS status = GiM_ERROR;
    OFS_ARCHIVE_INFO_REQUEST ofs_archive_info_req = {0, 0, 0, 0};
    OFS_ARCHIVE_INFORMATION archive_obj_info = {0, 0, 0, 0, 0, {0}, NULL};

    ofs_archive_info_req.object_tag = file_handle;
    if (OK == APIOfsGetArchiveInformation(&ofs_archive_info_req, &archive_obj_info))
    {
        *num_of_files = archive_obj_info.total_num_of_files;
        status = GiM_OK;
    }
    return status;
}

GiM_STATUS GIM_FILESYSTEM_getArchiveFileMembers(_in_ GiM_TAG file_handle, _in_ ULONG num_of_files, _out_ UBYTE **members)
{
    GiM_STATUS status = GiM_ERROR;
    ULONG member_index = 0;
    OFS_ARCHIVE_INFO_REQUEST ofs_archive_info_req = {0, 0, 0, 0};
    OFS_ARCHIVE_INFORMATION archive_obj_info = {0, 0, 0, 0, 0, {0}, NULL};

    if(NULL != members)
    {
        ofs_archive_info_req.object_tag = file_handle;
        ofs_archive_info_req.num_of_files = num_of_files;
        status = GiM_Malloc((num_of_files * sizeof(NSA_FILE_INFORMATION)), (void **)&archive_obj_info.nsa_file_info);
        if((GiM_OK == status) && (NULL != archive_obj_info.nsa_file_info))
        {
            status = GiM_MemSet(archive_obj_info.nsa_file_info, 0, (num_of_files * sizeof(NSA_FILE_INFORMATION)));
            if(GiM_OK == status)
            {
                if(OK == APIOfsGetArchiveInformation(&ofs_archive_info_req, &archive_obj_info))
                {
                    for(member_index = 0; member_index < num_of_files; member_index++)
                    {
                        status |= GiM_Malloc((sizeof(UBYTE) * archive_obj_info.nsa_file_info[member_index].content_url_length),
                                              (void **)&archive_obj_info.nsa_file_info[member_index].content_url);
                    }
                    if((GiM_OK == status) && (OK == APIOfsGetArchiveInformation(&ofs_archive_info_req, &archive_obj_info)))
                    {
                        for(member_index = 0; member_index < num_of_files; member_index++)
                        {
                            if(NULL != members[member_index])
                            {
                                status |= GiM_MemCpy(members[member_index],
                                                     archive_obj_info.nsa_file_info[member_index].content_url,
                                                     (sizeof(UBYTE) * archive_obj_info.nsa_file_info[member_index].content_url_length));
                            }
                        }
                        if(GiM_OK == status)
                        {
                            for(member_index = 0; member_index < num_of_files; member_index++)
                            {
                                GiM_Free((void**)&archive_obj_info.nsa_file_info[member_index].content_url);
                            }
                        }
                    }
                }
            }
        }
        if (archive_obj_info.nsa_file_info != NULL)
            GiM_Free((void **)&archive_obj_info.nsa_file_info);
    }

    return status;
}

#ifdef FEATURE_MHC_SUPPORT
#ifdef FEATURE_GIRGIT_MANAGER
GiM_STATUS GIM_FILESYSTEM_CreateMHCClient(GiM_MHC_APP_INFO *app_info, BOOLEAN tuner_required)
#else
GiM_STATUS GIM_FILESYSTEM_CreateMHCClient(GiM_MHC_APP_INFO *app_info)
#endif
{
    GiM_STATUS status = GiM_ERROR;

    if(f_gim_mhc_client_info.client_handle != 0)
    {
        GIM_FILESYSTEM_DestroyMHCClient();
    }

    GiM_MemCpy(&f_gim_mhc_client_info.app_info, app_info, sizeof(GiM_MHC_APP_INFO));
    f_gim_mhc_client_info.session_state = GiM_MHC_SESSION_STATE_NOT_INIT;
#ifdef FEATURE_GIRGIT_MANAGER
    if(tuner_required)
    {
	    wait_for_serv_state=TRUE;
		status = GiM_OK;
    }
    else
    {
#endif
       /* Create client with MHC */
       status = CreateClient(f_gim_mhc_client_info.app_info.app_name);

#ifdef FEATURE_GIRGIT_MANAGER
    }
#endif
    GiM_DBG(("GIM_FILESYSTEM_InitMHC :: CreateClient Client app name[%s] status [0x%x]",
                                f_gim_mhc_client_info.app_info.app_name,status));

    return status;
}

void GIM_FILESYSTEM_CreateMHCSession(void)
{
    GiM_STATUS status = GiM_ERROR;

    if(f_gim_mhc_client_info.session_state == GiM_MHC_SESSION_STATE_NOT_INIT)
    {
        status = CreateSession(f_gim_mhc_client_info.client_handle,
                f_gim_mhc_client_info.app_info.app_id,
                f_gim_mhc_client_info.app_info.app_root_pid,
                f_gim_mhc_client_info.app_info.max_open_files);
         GiM_DBG(("clientListner :: CreateSession session_handle[%d] status [0x%x]",f_gim_mhc_client_info.session_handle,status));
    }
}

GiM_STATUS GIM_FILESYSTEM_DestroyMHCClient(void)
{
    GiM_STATUS status = GiM_OK;
    MHC_API_STATUS mhc_status = MHC_API_STATUS_NOT_OK;
    DATA_SERVICE_ACTION_PARAM data_service_action_param = {{0}};
    UBYTE service_type = CLIENT_GetServiceTypeOfDataService();

    GiM_ENTRY_DBG(("GIM_FILESYSTEM_DestroyMHCClient"));

	f_gim_mhc_modules_info.num_of_files = 0;
	GiM_Free((void**)&f_gim_mhc_modules_info.module_info);
	
    if(f_gim_mhc_client_info.client_handle != 0)
    {
        mhc_status = MHC_API_CLIENT_DestroyClient(f_gim_mhc_client_info.client_handle);
        GiM_DBG(("GIM_FILESYSTEM_DestroyMHCClient : MHC_API_CLIENT_DestroyClient mhc_status = [0x%x]",mhc_status));
        if(mhc_status == MHC_API_STATUS_OK)
        {
            f_gim_mhc_client_info.client_handle = 0;
            f_gim_mhc_client_info.session_handle = 0;
            f_gim_mhc_client_info.session_state = GiM_MHC_SESSION_STATE_NOT_INIT;
            data_service_action_param.ds_param_type = DATA_SERVICE_PARAM_TYPE_SERVICE_TYPE;
            data_service_action_param.ds_param.service_type = &service_type;
            APIDataServiceAction(DATA_SERVICE_ACTION_TYPE_DISABLE,&data_service_action_param);
            status = GiM_OK;
        }
        else
        {
            status = GiM_ERROR;
        }
    }
    GiM_DBG(("GIM_FILESYSTEM_DestroyMHCClient : status = [%d]",status));

    GiM_EXIT_DBG(("GIM_FILESYSTEM_DestroyMHCClient"));
    return status;
}

static GiM_STATUS CreateClient(_in_ UBYTE *app_name)
{
    GiM_STATUS status = GiM_ERROR;
    MHC_API_TAG data = NULL;
    MHC_API_CLIENT_INFO client_info = {{0}};
    MHC_API_STATUS mhc_status = MHC_API_STATUS_NOT_OK;
    DATA_SERVICE_ACTION_PARAM data_service_action_param = {{0}};
    UBYTE service_type = CLIENT_GetServiceTypeOfDataService();

    GiM_ENTRY_DBG(("CreateClient"));
    if(app_name == NULL)
    {
        GiM_ERROR_DBG(("CreateClient : app_name = NULL "));
        return GiM_ERROR;
    }

    mhc_status = MHC_API_Init(data);
    GiM_DBG(("CreateClient : MHC_API_Init mhc_status = [0x%x]",mhc_status));
    if ((mhc_status == MHC_API_STATUS_OK) || (mhc_status == MHC_API_STATUS_MHC_ALREADY_INITIALIZED))
    {
        strcpy((char*)client_info.app_name, (char*)app_name);
        client_info.listener = Mhclistner;
        client_info.user_context = 0;
        mhc_status = MHC_API_CLIENT_CreateClient(&client_info,(MHC_API_HANDLE*)&f_gim_mhc_client_info.client_handle);
        GiM_DBG(("CreateClient : MHC_API_CLIENT_CreateClient mhc_status = [0x%x] \t client_handle = [0x%x] app_name = %s",mhc_status,f_gim_mhc_client_info.client_handle,client_info.app_name));
        if (mhc_status == MHC_API_STATUS_OK)
        {
            data_service_action_param.ds_param_type = DATA_SERVICE_PARAM_TYPE_SERVICE_TYPE;
            data_service_action_param.ds_param.service_type = &service_type;
            APIDataServiceAction(DATA_SERVICE_ACTION_TYPE_ENABLE,&data_service_action_param);
            status = GiM_OK;
        }
        else
        {
            GiM_ERROR_DBG(("CreateClient : MHC_API_CLIENT_CreateClient returned Error"));
        }
    }
    else
    {
        GiM_ERROR_DBG(("CreateClient : MHC_API_Init returned Error"));
    }

    GiM_DBG(("CreateClient : status = [%d]",status));
    GiM_EXIT_DBG(("CreateClient"));
    return status;
}

static GiM_STATUS CreateSession(_in_ ULONG client_handle,  _in_ UBYTE app_id, _in_ USHORT root_pid,_in_ USHORT max_open_files)
{
    GiM_STATUS status = GiM_ERROR;
    MHC_API_STATUS mhc_status = MHC_API_STATUS_NOT_OK;
    MHC_API_SESSION_INFO session_info;
    MHC_API_SESSION_EXTRA_DATA extra_data;

    GiM_ENTRY_DBG(("CreateSession"));

    session_info.app_id = app_id;
    session_info.app_pid = root_pid;
    session_info.media_connection = f_gim_mhc_client_info.app_info.media_connection;
    session_info.max_open_files = max_open_files;
    session_info.flags = MHC_API_SESSION_FLAG_ACQUIRE_AC;
    extra_data.data_type = MHC_API_SESSION_DATA_TYPE_AC_TIMEOUT;
    session_info.extra_data_count = 1;
    extra_data.data = 0;
    session_info.extra_data = &extra_data;
    mhc_status = MHC_API_SESSION_CreateSession((MHC_API_HANDLE)client_handle,
                    (MHC_API_HANDLE*)&f_gim_mhc_client_info.session_handle, &session_info);
    GiM_DBG(("CreateSession : MHC_API_SESSION_CreateSession mhc_status = [0x%x]  \t client_handle = [0x%x]\t session_handle = [0x%x] ",mhc_status,client_handle,f_gim_mhc_client_info.session_handle));
    if (mhc_status == MHC_API_STATUS_OK)
    {
        f_gim_mhc_client_info.session_state = GiM_MHC_SESSION_STATE_STARTED;
        status = GiM_OK;
    }
    else
    {
        GiM_ERROR_DBG(("CreateSession : MHC_API_SESSION_CreateSession returned Error"));
    }

    GiM_DBG(("CreateSession : status = [%d]",status));
    GiM_EXIT_DBG(("CreateSession"));
    return status;
}

static GiM_STATUS ResumeSession(void)
{
    GiM_STATUS status = GiM_ERROR;
    MHC_API_STATUS mhc_status = MHC_API_STATUS_NOT_OK;

    GiM_ENTRY_DBG(("ResumeSession"));

     if (f_gim_mhc_client_info.session_state == GiM_MHC_SESSION_STATE_SUSPEND)
    {
        /* Assign current Xconnection to MHC */
        mhc_status = MHC_API_SESSION_AssignConnection(f_gim_mhc_client_info.session_handle,f_gim_mhc_client_info.app_info.media_connection);

        GiM_DBG(("ResumeSession : MHC_API_SESSION_AssignConnection mhc_status = [0x%x]",mhc_status));
        if (mhc_status == MHC_API_STATUS_OK)
        {
            /* Resume session */
            mhc_status = MHC_API_SESSION_ResumeSession(f_gim_mhc_client_info.session_handle);
            GiM_DBG(("TryToResumeSession : MHC_API_SESSION_ResumeSession mhc_status = [0x%x]",
                        mhc_status));
            if (mhc_status != MHC_API_STATUS_OK)
            {
                status = GiM_ERROR;
                GiM_ERROR_DBG(("ResumeSession : MHC_API_SESSION_ResumeSession returned Error"));
            }
            else
            {
                f_gim_mhc_client_info.session_state = GiM_MHC_SESSION_STATE_RESUMING;
            }
        }
        else
        {
            status = GiM_ERROR;
            GiM_ERROR_DBG(("ResumeSession : MHC_API_SESSION_AssignConnection returned Error"));
        }
    }
    GiM_DBG(("ResumeSession : status = [%d]",status));
    GiM_EXIT_DBG(("ResumeSession"));
    return status;
}

/* Open File from MHC */
static GiM_STATUS
    MHC_OpenFile(_in_ UBYTE*            file_url,
                        _in_ ULONG session_handle,
                       _in_ ULONG             user_handle,
                       _in_ fpFileHandler     file_handler,
                       _out_ GiM_TAG*         file_handle)
{
    GiM_STATUS  status = GiM_ERROR;
    MHC_API_STATUS mhc_status = MHC_API_STATUS_NOT_OK;
    UBYTE       *file_name  = NULL;
    UBYTE   file_index = 0;
    BOOLEAN is_file_found = FALSE;
    UBYTE* file_data = NULL;
    GiM_FILE_LIST_ENTRY *file_entry = NULL;
	GiM_MHC_CLIENT_MEMORY client_memory;
	
    GiM_ENTRY_DBG(("MHC_OpenFile"));

    *file_handle = GiM_INVALID_HANDLE;

    status =  GiM_StrrChr((const UBYTE*)file_url, '/',&file_name);
    GiM_DBG(("MHC_OpenFile file_url = %s \t file_name= %s \t session_handle = 0x%x\n",file_url,(file_name+1),session_handle));

    if(status == GiM_OK)
    {
        for(file_index =0; file_index < f_gim_mhc_modules_info.num_of_files; file_index++)
        {
            status = GiM_StrCmp(file_name+1,&f_gim_mhc_modules_info.module_info[file_index].name,&is_file_found);

            if(status == GiM_OK && is_file_found == TRUE)
            {
                status = GiM_Malloc(f_gim_mhc_modules_info.module_info[file_index].size.lsb,(void**)&file_data);
                
                if(status == GiM_OK)
                {
                    client_memory.memory_size = f_gim_mhc_modules_info.module_info[file_index].size.lsb;
                    client_memory.memory = file_data;                   
                    if(MHC_API_STATUS_OK != (mhc_status = MHC_API_ACNM_OpenModuleByName((MHC_API_HANDLE)session_handle,(MHC_API_HANDLE *)file_handle,(file_name+1),
                                                                                                        MHC_API_MODULE_STORAGE_TYPE_CLIENT_MEMORY,&client_memory)))
                    {
                        GiM_DBG(("MHC_OpenFile : Failed status =0x%x \t file_handle =0x%x",
                           mhc_status,*file_handle));

                        *file_handle = GiMUtil_GenerateHandle();
                        AddtoFileList(file_url,*file_handle,FALSE,user_handle, file_handler);
                        GiM_Free((void**)file_data);
                    }
                    else
                    {
                        GiM_DBG(("MHC_OpenFile : status =0x%x \t file_handle =0x%x",mhc_status,*file_handle));

                        status = AddtoFileList(file_url,*file_handle,TRUE,user_handle, file_handler);

                        GiM_DBG(("MHC_OpenFile : AddtoFileList : status =%d \t file_url =%s"
                          "\file_handle =0x%x \t user_handle =0x%x \t open_callback =0x%x",
                            status,file_url,*file_handle,user_handle,file_handler));

                        if(status == GiM_OK)
                        {
                            file_entry = GetFileEntryFromFileHandle(*file_handle);

                            if(file_entry != NULL)
                            {
                                file_entry->file_data = file_data;
                            }
                            status = GiM_ASYNCHRONOUS;
                        }
                    }
                    
                    if(status != GiM_ASYNCHRONOUS)
                    {
                         status = Notify_Open(*file_handle, GiM_ERROR,NULL, 0);
                    }
                }               
                break;
            }
        }

        if(file_index >= f_gim_mhc_modules_info.num_of_files)
        {
            status = GiM_ERROR;
        }
    }

    GiM_EXIT_DBG(("MHC_OpenFile"));
    return status;
}

static GiM_STATUS MHC_CloseFile(GiM_TAG file_handle)
{
    GiM_STATUS  status  = GiM_ERROR;
    GiM_ENTRY_DBG(("MHC_CloseFile"));

    if(MHC_API_MODULE_DeleteModule((MHC_API_HANDLE)file_handle) == MHC_API_STATUS_OK)
    {
        status = GiM_OK;
    }

    GiM_DBG(("MHC_CloseFile : MHC_API_MODULE_DeleteModule status = [0x%x]",status));

    GiM_EXIT_DBG(("MHC_CloseFile"));
    return status;
}

#ifdef FEATURE_MHC_SUPPORT
#ifdef FEATURE_GIRGIT_MANAGER
void GIM_FILESYSTEM_ServiceStateHandler( void * payload)
{
  	PL_SERVICE_STATUS*  service_status_payload  =   (PL_SERVICE_STATUS*)payload;
    	SERVICE_STATUS      service_status          =   service_status_payload->status;
	XCONNTYPE           xconn_type;
	STATUS status;
	
	if (wait_for_serv_state)
	{
	   status = APIGetXConnectionType(service_status_payload->xconnection, &xconn_type);
	   if ((xconn_type == XCONNTYPE_LIVE_VIEWING) && ((SS_SERVICE_RUNNING == service_status) ||(SS_SERVICE_UNAVAILABLE == service_status) || (SS_AWAITING_SERVICE_INFORMATION == service_status)))
	   {
	      wait_for_serv_state = FALSE;
          /* Create client with MHC */
          status = CreateClient(f_gim_mhc_client_info.app_info.app_name);
       }
	}
}
#endif
#endif

static void Mhclistner(ULONG client_id, MHC_API_HANDLE_TYPE handle_type,
                     MHC_API_HANDLE file_handle, MHC_API_EVENT event,
                     MHC_API_TAG payload)
{
    switch(handle_type)
    {
        case MHC_API_HANDLE_TYPE_CLIENT:
            ClientListner(client_id, file_handle, event, payload);
            break;

        case MHC_API_HANDLE_TYPE_SESSION:
            SessionListner(client_id, file_handle, event, payload);
            break;

        case MHC_API_HANDLE_TYPE_MODULE:
            ModuleListner(client_id, file_handle, event, payload);
            break;

        default:
            GiM_ERROR_DBG(("Mhclistner: Invalid Handle type"));
            break;
    }
}

static void ClientListner(ULONG client_id, MHC_API_HANDLE file_handle,
                    MHC_API_EVENT event, MHC_API_TAG payload)
{
    MHC_API_APPLICATION_INFO *app_info = (MHC_API_APPLICATION_INFO*)payload;

    GiM_DBG(("clientListner : Event [0x%x] client_id [0x%x]",event,client_id));
    switch(event)
    {
        case MHC_API_EVENT_CLIENT_APPLICATION_FOUND:
            if (app_info != NULL)
            {
                GiM_DBG(("clientListner : MHC_API_EVENT_CLIENT_APPLICATION_FOUND media_connection[0x%x] app_pid[0x%x] app_id[0x%x]",
                        app_info->media_connection,app_info->app_pid,app_info->app_id));

                f_gim_mhc_client_info.app_info.media_connection = app_info->media_connection;
                f_gim_mhc_client_info.app_info.app_id = app_info->app_id;
                f_gim_mhc_client_info.app_info.app_root_pid = app_info->app_pid;

                if(f_gim_mhc_client_info.session_state == GiM_MHC_SESSION_STATE_NOT_INIT)
                {
                    APISendSelfEvent(AP_EV_MISC_GiM_MHC_APP_FOUND,payload,sizeof(MHC_API_APPLICATION_INFO));
                }
                else
                {
                    ResumeSession();
                }
            }
            break;

        case MHC_API_EVENT_CLIENT_APPLICATION_NOT_FOUND:
            GiM_DBG(("clientListner : MHC_API_EVENT_CLIENT_APPLICATION_NOT_FOUND"));
            break;

        case MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS:
            GiM_DBG(("clientListner : MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS"));
            break;

        default:
            GiM_DBG(("clientListner : Event not Handled %x",event));
            break;
    }
}

static void SessionListner(ULONG client_id, MHC_API_HANDLE file_handle,
                    MHC_API_EVENT event, MHC_API_TAG payload)
{
    USHORT module_count = 0;
    USHORT total_module_count = 0;
    MHC_API_NM_MODULE_INFO *module_info = NULL;
    int i = 0;

    switch(event)
    {
        case MHC_API_EVENT_SESSION_AC_ACQUIRED:
            GiM_DBG(("SessionListner : MHC_API_EVENT_SESSION_AC_ACQUIRED AC Version[0x%x] client_id[0x%x]",*((UBYTE*)payload),client_id));
            f_gim_mhc_client_info.session_state = GiM_MHC_SESSION_STATE_RUNNING;

            /* Get the total number of modules */
            MHC_API_ACNM_GetModuleCount(f_gim_mhc_client_info.session_handle,&f_gim_mhc_modules_info.num_of_files);

            GiM_Malloc((f_gim_mhc_modules_info.num_of_files * sizeof(MHC_API_NM_MODULE_INFO)),
                                    (void **)&f_gim_mhc_modules_info.module_info);

            MHC_API_ACNM_GetModuleInfoByIndex(f_gim_mhc_client_info.session_handle,
                                    0, f_gim_mhc_modules_info.num_of_files,
                                    f_gim_mhc_modules_info.module_info, &f_gim_mhc_modules_info.num_of_files);

            HandleGirgitEvent(EV_OFS_START_URL_TRIGGER,f_gim_mhc_client_info.app_info.start_file_name);
            break;

        case MHC_API_EVENT_SESSION_AC_TIMED_OUT:
            GiM_DBG(("SessionListner : MHC_API_EVENT_SESSION_AC_TIMED_OUT client_id[0x%x]",client_id));
            f_gim_mhc_client_info.session_state = GiM_MHC_SESSION_STATE_RUNNING;
            break;

        case MHC_API_EVENT_SESSION_SUSPENDED:
        case MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS:
            GiM_DBG(("SessionListner : session suspend event[0x%x] mhc_status[0x%x]",event,(MHC_API_STATUS)payload));
            f_gim_mhc_client_info.session_state = GiM_MHC_SESSION_STATE_SUSPEND;
            f_gim_mhc_client_info.app_info.media_connection = 0;
            if(f_gim_file_list!=NULL) 
            {
                ModuleListner(client_id,f_gim_file_list->file_handle,MHC_API_EVENT_MODULE_TIMED_OUT,NULL);
            }
            break;

        case MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS:
            GiM_DBG(("SessionListner : MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS mhc_status[0x%x]",(MHC_API_STATUS)payload));
            if ((MHC_API_STATUS)payload == MHC_API_STATUS_OK)
            {
                f_gim_mhc_client_info.session_state = GiM_MHC_SESSION_STATE_RUNNING;
            }
            else
            {
                f_gim_mhc_client_info.session_state = GiM_MHC_SESSION_STATE_SUSPEND;
                ResumeSession();
            }
            break;

        default:
            GiM_DBG(("SessionListner: Event not Handled %x",event));
            break;
    }
}

static void ModuleListner(ULONG client_id, MHC_API_HANDLE file_handle,
                    MHC_API_EVENT event, MHC_API_TAG payload)
{
    GiM_PL_OFS_OBJECT_ACQUIRED      oa_payload = {0};

    GiM_PL_OFS_OBJECT_NOT_ACQUIRED  ona_payload = {0};

	GiM_FILE_LIST_ENTRY *file_entry = NULL;
			
    GiM_DBG(("ModuleListner : Event = 0x%x",event));

    switch(event)
    {
        case MHC_API_EVENT_MODULE_OPENED:
            if (payload != NULL)
            {
                oa_payload.object_size = ((MHC_API_MODULE_DATA*)payload)->data_length.lsb;
                oa_payload.object_tag = file_handle;
                oa_payload.obj_ptr = ((MHC_API_MODULE_DATA*)payload)->data;

                GiM_SendSelfEvent(GiM_EV_FILE_ACQUIRED,
                                   &oa_payload,
                                   sizeof(GiM_PL_OFS_OBJECT_ACQUIRED));

            }
            break;

        case MHC_API_EVENT_MODULE_ACQUISITION_FAILED:
        case MHC_API_EVENT_MODULE_TIMED_OUT:
        case MHC_API_EVENT_MODULE_CLIENT_MEMORY_INADEQUATE_STATUS:
            ona_payload.object_tag = file_handle;
            ona_payload.status = GiM_ERROR;
			file_entry = GetFileEntryFromFileHandle(file_handle);
			
			if(file_entry != NULL)
			{
				GiM_Free((void**)file_entry->file_data);
			}

            GiM_SendSelfEvent(GiM_EV_FILE_NOT_ACQUIRED,
                                   &ona_payload,
                                   sizeof(GiM_PL_OFS_OBJECT_NOT_ACQUIRED));

            break;

        default:
            GiM_DBG(("ModuleListner : Event not Handled"));
            break;
    }
}
#endif

#endif

