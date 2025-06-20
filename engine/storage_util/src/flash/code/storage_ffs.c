/*******************************************************************************
* Copyright (c) 2006 : NDS - News Digital Systems *
* *
* P R O P R I E T A R Y C O N F I D E N T I A L *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd. *
* without whose prior written permission its contents must not be published, *
* adapted or reproduced in any form or disclosed or issued to any third party.*
******************************************************************************/
/*! \file storage_ffs.c
* \brief file for flash related functionality.
*
* \module name STORAGE_UTIL
* \author RavichandranR
*
*******************************************************************************/

#include "type.h"

#ifdef FEATURE_FFS 

#include "apitype.h"
#include "api_ffs.h"
#include "api_cmm.h"
#include "locator.h"
#include "storage_ffs.h"
#include "storage_debug.h"

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

/* Function definitions */

/* Deletes a FFS file identified by file_id */
FFS_ERROR FFSINFDelete(_in_ UBYTE* file_name)
{
    FFS_ERROR   status = FFS_ERR_PARAMETER;

    FLASH_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE_FUN,
        "FFSINFDelete","Entry"));

    if(file_name != NULL)
    {
        FLASH_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,
            "FFSINFDelete : fileName [%s]",file_name));
        status = APIFFS_Delete((const UBYTE*)file_name);
        FLASH_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,
            "FFSINFDelete : APIFFS_Delete status [%d]",status));
    }
    else
    {
        FLASH_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE_FUN,
            "FFSINFDelete : <Invalid parameter> file_name is NULL... "
            "status [%d]",status));
    }

    FLASH_FUNC_EXIT((CORE_SEVERITY_ENTRY, INS_FILE_LINE_FUN,"FFSINFDelete",
        "Exit"));
    return status;
}

/* Get the size of an FFS file identified by file_id    */
FFS_ERROR FFSINFGetSize(_in_ ULONG file_id, _out_ ULONG* file_size)
{
    FFS_ERROR   status = FFS_ERR_PARAMETER;

    FLASH_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE_FUN,
        "FFSINFGetSize","Entry"));

    if(file_size != NULL)
    {
        FLASH_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,
            "FFSINFGetSize : file_id [%d]",file_id));
        status = APIFFS_GetFileSize((const ULONG)file_id, file_size);
        FLASH_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,
            "FFSINFGetSize : APIFFS_GetFileSize status [%d] file_size [%d]",
            status,*file_size));
    }
    else
    {
        FLASH_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE_FUN,
            "FFSINFGetSize : <Invalid parameter> status [%d] file_id [%d]",
            status,file_id));
    }

    FLASH_FUNC_EXIT((CORE_SEVERITY_ENTRY, INS_FILE_LINE_FUN,
        "FFSINFGetSize","Exit"));
    return status;
}

/* Gets the info of an already opened file, (file Id and file Size) of an 
FFS file identified by file_name    */
FFS_ERROR FFSINFGetFileInfo(_in_ UBYTE *file_name, _out_ ULONG *file_id,
                  _out_ ULONG *file_size)
{
    FFS_ERROR   status = FFS_ERR_PARAMETER;

    FLASH_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE_FUN,
        "FFSINFGetFileInfo","Entry"));

    if(file_name != NULL && file_size != NULL && file_id != NULL)
    {
        FLASH_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,
            "FFSINFGetFileInfo : file_name [%s]",file_name));
        status = APIFFS_GetFileInfo((const UBYTE *)file_name, file_id,
            file_size);
        FLASH_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,
            "FFSINFGetFileInfo : APIFFS_GetFileInfo status [%d] file_id [%d]"
            "file_size [%d]", status,*file_id,*file_size));
    }
    else
    {
        FLASH_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE_FUN,
            "FFSINFGetSize : <Invalid parameter> file_name [0x%x] "
            "file_size[0x%x] file_id[0x%x] status [%d]", file_name,*file_size,
            *file_id,status));
    }

    FLASH_FUNC_EXIT((CORE_SEVERITY_ENTRY, INS_FILE_LINE_FUN,
        "FFSINFGetFileInfo","Exit"));
    return status;
}

/* Reads the FFS file identified by file_id, from "offset" bytes upto "size" 
bytes into "data"  */
FFS_ERROR FFSINFRead(_in_ ULONG file_id, _in_ ULONG offset, _out_ UBYTE *data, 
    _in_ ULONG* size)
{
    FFS_ERROR   status = FFS_ERR_PARAMETER;

    FLASH_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE_FUN,"FFSINFRead",
        "Entry"));

    if(data != NULL && size != NULL)
    {
        FLASH_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,
            "FFSINFRead : file_id [%d] offset [%d] BytestoRead [%d]",
            file_id,offset,*size));
        
        status = APIFFS_Read((const ULONG)file_id, (const ULONG)offset,
            data, size);
        
        FLASH_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,
            "FFSINFRead : APIFFS_Read status [%d] data [0x%x] BytesRead [%d] ",
            status,data,*size));
    }
    else
    {
        FLASH_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE_FUN,
            "FFSINFRead : <Invalid parameter> data [0x%x] size[0x%x]"
            " status [%d]", data,size,status));
    }

    FLASH_FUNC_EXIT((CORE_SEVERITY_ENTRY, INS_FILE_LINE_FUN,"FFSINFRead",
        "Exit"));
    return status;
}

/* Write "data" to an FFS file identified by file_id, starting from "offset" 
bytes upto "size" */
FFS_ERROR FFSINFWrite(_in_ ULONG file_id, _in_ ULONG offset, _in_ UBYTE *data,
    _in_ ULONG size)
{
    FFS_ERROR   status = FFS_ERR_PARAMETER;

    FLASH_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE_FUN,
        "FFSINFWrite","Entry"));
    FLASH_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN, "FFSINFWrite :"
        "file_id [%d] offset [%d] size [%d] data [0x%x]", status,file_id,
        offset,size,data));
    
    if(data != NULL && size > 0)
    {
        FLASH_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN, "FFSINFWrite :"
            "file_id [%d] offset [%d] size [%d] data [0x%x]", status,file_id,
            offset,size,data));
        
        status = APIFFS_Write((const ULONG)file_id, (const ULONG)offset, 
            (const UBYTE*)data, (const ULONG)size, 0);
        
        FLASH_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,"FFSINFWrite : "
            "APIFFS_Write status [%d]",status));
    }
    else
    {
        FLASH_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE_FUN, "FFSINFWrite : "
            "<Invalid parameter> data [0x%x] size[%d] status [%d]",data,size,
            status));
    }

    FLASH_FUNC_EXIT((CORE_SEVERITY_ENTRY, INS_FILE_LINE_FUN,
        "FFSINFWrite","Exit"));
    return status;
}

/* Opens the file with the given file name. 
- If create is TRUE then a new file is created and the existing file is deleted.
- If create is FALSE, then the existing file is opened and no new file is 
created.If the file does not exist then an ERROR is returned. */

FFS_ERROR FFSINFGetFile(_in_ UBYTE *file_name, _in_ OPEN_MODE file_open_mode, 
    _in_ ULONG file_size, _in_ BOOLEAN create, _out_ ULONG* file_id)
{
    FFS_ERROR status = FFS_ERR_PARAMETER;

    FLASH_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE_FUN,
        "FFSINFGetFile","Entry"));

    if(file_name != NULL && file_id != NULL)
    {
        FLASH_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,
            "FFSINFGetFile : file_name [%s] file_open_mode [%d] file_size [%d]"
            "create [%d]", file_name,file_open_mode,file_size,create));

        status = APIFFS_Open((const UBYTE*)file_name, file_open_mode, 
            file_size, create, file_id, 0);

        FLASH_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,
            "FFSINFGetFile : APIFFS_Open status [%d] file_id [%d]",
            status,*file_id));
    }
    else
    {
        FLASH_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE_FUN,
            "FFSINFGetFile : <Invalid parameter> file_name [0x%x] file_id[0x%x]"
            "status [%d]",file_name,*file_id,status));
    }

    FLASH_FUNC_EXIT((CORE_SEVERITY_ENTRY, INS_FILE_LINE_FUN,
        "FFSINFWrite","Exit"));
    return status;
}

/*Get the contents of a file identified by file_name. This function allocates 
memory for file data and  returns the pointer to it.*/
UBYTE* FFSINFGetFileData(_in_ UBYTE *file_name, _out_ ULONG* size)
{
    ULONG       file_id     = 0;
    ULONG       file_size   = 0;
    UBYTE*      data        = NULL;     
    FFS_ERROR   status      = FFS_ERR_PARAMETER;

    FLASH_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE_FUN,
        "FFSINFGetFileData", "Entry"));

    if(file_name != NULL && size != NULL)
    {
        FLASH_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,
            "FFSINFGetFileData : file_name [%s]",file_name));
        status = APIFFS_Open((const UBYTE*)file_name, O_RDWR, 0, FALSE, 
            &file_id, 0);
        FLASH_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,
            "FFSINFGetFileData : APIFFS_Open status [%d] file_id [%d]",
            status,file_id));

        if (FFS_ERR_OK == status)
        {
            status = APIFFS_GetFileSize((const ULONG) file_id, &file_size);
            FLASH_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,
                "FFSINFGetFileData : APIFFS_GetFileSize status [%d] "
                "file_id [%d] file_size [%d]",
                status,file_id,file_size));
            if (FFS_ERR_OK == status)
            {
                data = APIMalloc((size_t)file_size);
                if(data)
                {
                    FLASH_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,
                        "FFSINFGetFileData: Memory allocated for size [%d] "
                        "data [0x%x]",file_size,data));
                    status = APIFFS_Read(file_id, 0, data, &file_size);
                    FLASH_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,
                        "FFSINFGetFileData : APIFFS_Read status [%d] "
                        "BytesRead [%d]",status,file_size));

                    if (FFS_ERR_OK == status)
                    {
                        *size = file_size;
                    }
                    else
                    {
                        APIFree(data);
                        data = NULL;
                    }
                }
                else
                {
                    FLASH_FATAL((CORE_SEVERITY_FATAL, INS_FILE_LINE_FUN,
                        "FFSINFGetFileData: Failed memory allocation "
                        "for size [%d]",file_size));
                }
                status |= APIFFS_Close(file_id);
                FLASH_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,
                    "FFSINFGetFileData : APIFFS_Close status [%d] "
                    "file_id [%d]",status,file_id));
            }
        }
    }
    else
    {
        FLASH_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE_FUN,
            "FFSINFGetFileData : <Invalid parameter> file_name [0x%x]"
            "size[0x%x]", file_name,size));
    }

    FLASH_FUNC_EXIT((CORE_SEVERITY_ENTRY, INS_FILE_LINE_FUN,
        "FFSINFGetFileData","Exit"));
    return data;
}

/* Closes the file with the given file ID */
FFS_ERROR FFSINFClose(_in_ ULONG file_id)
{
    FFS_ERROR   status  = FFS_ERR_PARAMETER;

    FLASH_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE_FUN, "FFSINFClose",
        "Entry"));

    status = APIFFS_Close((const ULONG)file_id);
    FLASH_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN, 
        "FFSINFClose : APIFFS_Close status [%d] file_id [%d]",status,file_id));

    FLASH_FUNC_EXIT((CORE_SEVERITY_ENTRY, INS_FILE_LINE_FUN,
        "FFSINFClose","Exit"));
    return status;
}

FFS_ERROR FFSINFCreateDirectory(_in_ UBYTE *directory_name)
{
    FFS_ERROR status = FFS_ERR_PARAMETER;

    FLASH_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE_FUN,
        "FFSINFCreateDirectory","Entry"));

    if (NULL != directory_name)
    {
        status = APIFFS_CreateDirectory(directory_name);
        FLASH_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,
            "FFSINFCreateDirectory : directory [%s] status [%d]",
            directory_name, status));
    }
    else
    {
        FLASH_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE_FUN,
            "FFSINFCreateDirectory : <Invalid parameter> "
            "directory name is NULL status [%d]", status));
    }

    FLASH_FUNC_EXIT((CORE_SEVERITY_ENTRY, INS_FILE_LINE_FUN,
        "FFSINFCreateDirectory","Exit"));
    return status;
}

FFS_ERROR FFSINFDeleteDirectory(_in_ UBYTE *directory_name)
{
    FFS_ERROR status = FFS_ERR_PARAMETER;

    FLASH_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE_FUN,
        "FFSINFDeleteDirectory","Entry"));

    if (NULL != directory_name)
    {
        status = APIFFS_DeleteDirectory(directory_name);
        FLASH_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,
            "FFSINFDeleteDirectory : directory [%s] status [%d]",
            directory_name, status));
    }
    else
    {
        FLASH_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE_FUN,
            "FFSINFDeleteDirectory : <Invalid parameter>"
            "directory name is NULL status [%d]",status));
    }

    FLASH_FUNC_EXIT((CORE_SEVERITY_ENTRY, INS_FILE_LINE_FUN,
        "FFSINFDeleteDirectory","Exit"));
    return status;
}

ULONG FFSINFGetNumOfFiles(_in_ UBYTE *directory_name)
{
    FFS_ERROR status            = FFS_ERR_PARAMETER;
    ULONG no_of_active_files = 0;

    FLASH_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE_FUN,
        "FFSINFGetNumOfFiles", "Entry"));

    if (NULL != directory_name)
    {
        status = APIFFS_GetNoOfActiveFileNames(directory_name, 
            &no_of_active_files);
        if (FFS_ERR_OK != status)
        {
            no_of_active_files = 0;
        }
        FLASH_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,
            "FFSINFGetNumOfFiles : directory [%s] no_of_active_files[%d]"
            "status[%d]", directory_name, no_of_active_files, status));
    }
    else
    {
        FLASH_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE_FUN,
            "FFSINFGetNumOfFiles : <Invalid parameter> directory "
            "name is NULL"));
    }

    FLASH_FUNC_EXIT((CORE_SEVERITY_ENTRY, INS_FILE_LINE_FUN,
        "FFSINFGetNumOfFiles", "Exit"));
    return no_of_active_files;
}

FFS_ERROR FFSINFGetFileNames(_in_ UBYTE *directory_name, 
    _in_out_ FFS_ACTIVE_FILES_INFO *active_file_info)
{
    FFS_ERROR status = FFS_ERR_PARAMETER;

    FLASH_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE_FUN,
        "FFSINFGetFileNames", "Entry"));

    if ((NULL != directory_name) && (NULL != active_file_info))
    {
        status = APIFFS_GetAllActiveFileNames(directory_name, active_file_info);
        FLASH_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE_FUN,
            "FFSINFGetFileNames : directory [%s] status [%d] "
            "no_of_active_files[%d]", directory_name, status, 
            active_file_info->no_of_active_files));
    }
    else
    {
        FLASH_ERROR((CORE_SEVERITY_WARNING,INS_FILE_LINE_FUN,
            "FFSINFGetFileNames : <Invalid parameter> directory name or "
            "active_file_info is NULL. status [%d]",status));
    }

    FLASH_FUNC_EXIT((CORE_SEVERITY_ENTRY, INS_FILE_LINE_FUN,
        "FFSINFGetFileNames","Exit"));
    return status;
}

#endif /* FEATURE_FFS */

