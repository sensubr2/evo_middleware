/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Core EPG Engine
*  Task/Module Name    :  Interface to EPG Engine used by the package
*                         EPGEngine in the microchai Java VM
*  File Name           :  FFS.c
*  Author              :  LatishG
*  Originated          :  05/05/06
*
*  Description         :  Flash File System, infrastructure
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   latishg  $$Date:   Jun 09 2006 12:14:20  $
*
******************************************************************************/

#include "type.h"

#ifdef FEATURE_FFS

#include "apitype.h"
#include "api_ffs.h"
#include "api_cmm.h"
#include "ffsinf.h"
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_FFSINF_DBG(params)
#else
    #define EPGE_DBG(params)

#endif
/* Function definitions */

/* Deletes a FFS file identified by file_id */
FFS_ERROR
    ENGAPIFFSINFDelete(_in_ UBYTE* file_name)
    {
        FFS_ERROR   status = FFS_ERR_PARAMETER;

        EPGE_ENTRY_DBG(("ENGAPIFFSINFDelete"));

        if(file_name != NULL)
        {
            EPGE_DBG(("ENGAPIFFSINFDelete : fileName [%s]",file_name));
            status = APIFFS_Delete((const UBYTE*)file_name);
            EPGE_DBG(("ENGAPIFFSINFDelete : APIFFS_Delete status [%d]",status));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIFFSINFDelete : <Invalid parameter> file_name is NULL... status [%d]",status));
        }

        EPGE_EXIT_DBG(("ENGAPIFFSINFDelete"));
        return status;
    }

/* Get the size of an FFS file identified by file_id    */
FFS_ERROR
    ENGAPIFFSINFGetSize(_in_ ULONG file_id, _out_ ULONG* file_size)
    {
        FFS_ERROR   status = FFS_ERR_PARAMETER;

        EPGE_ENTRY_DBG(("ENGAPIFFSINFGetSize"));

        if(file_size != NULL)
        {
            EPGE_DBG(("ENGAPIFFSINFGetSize : file_id [%d]",file_id));
            status = APIFFS_GetFileSize((const ULONG)file_id, file_size);
            EPGE_DBG(("ENGAPIFFSINFGetSize : APIFFS_GetFileSize status [%d] file_size [%d]",status,file_size));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIFFSINFGetSize : <Invalid parameter> file_size is NULL... status [%d] file_id [%d]",
                                                                                        status,file_id));
        }

        EPGE_EXIT_DBG(("ENGAPIFFSINFGetSize"));
        return status;
    }

/* Gets the info of an already opened file, (file Id and file Size) of an FFS file identified by file_name    */
FFS_ERROR
    ENGAPIFFSINFGetFileInfo(_in_ UBYTE *file_name, _out_ ULONG *file_id,
                                 _out_ ULONG *file_size)
    {
        FFS_ERROR   status = FFS_ERR_PARAMETER;

        EPGE_ENTRY_DBG(("ENGAPIFFSINFGetFileInfo"));

        if(file_name != NULL && file_size != NULL && file_id != NULL)
        {
            EPGE_DBG(("ENGAPIFFSINFGetFileInfo : file_name [%s]",file_name));
            status = APIFFS_GetFileInfo((const UBYTE *)file_name, file_id,
                                 file_size);
            EPGE_DBG(("ENGAPIFFSINFGetFileInfo : APIFFS_GetFileInfo status [%d] file_id [%d] file_size [%d]",
                                                                                            status,file_id,file_size));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIFFSINFGetSize : <Invalid parameter> file_name [0x%x] file_size[0x%x] file_id[0x%x] status [%d]",
                                                                                            file_name,file_size,file_id,status));
        }

        EPGE_EXIT_DBG(("ENGAPIFFSINFGetFileInfo"));
        return status;
    }

/* Reads the FFS file identified by file_id, from "offset" bytes upto "size" bytes into "data"  */
FFS_ERROR
    ENGAPIFFSINFRead(_in_ ULONG file_id, _in_ ULONG offset, _out_ UBYTE *data, _in_ ULONG* size)
    {
        FFS_ERROR   status = FFS_ERR_PARAMETER;

        EPGE_ENTRY_DBG(("ENGAPIFFSINFRead"));

        if(data != NULL && size != NULL)
        {
            EPGE_DBG(("ENGAPIFFSINFRead : file_id [%d] offset [%d] BytestoRead [%d]",file_id,offset,*size));
            status = APIFFS_Read((const ULONG)file_id, (const ULONG)offset, data, size);
            EPGE_DBG(("ENGAPIFFSINFRead : APIFFS_Read status [%d] data [0x%x] BytesRead [%d] ",status,data,*size));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIFFSINFRead : <Invalid parameter> data [0x%x] size[0x%x] status [%d]",data,size,status));
        }

        EPGE_EXIT_DBG(("ENGAPIFFSINFRead"));
        return status;
    }

/* Write "data" to an FFS file identified by file_id, starting from "offset" bytes upto "size" */
FFS_ERROR
    ENGAPIFFSINFWrite(_in_ ULONG file_id, _in_ ULONG offset, _in_ UBYTE *data, _in_ ULONG size)
    {
        FFS_ERROR   status = FFS_ERR_PARAMETER;

        EPGE_ENTRY_DBG(("ENGAPIFFSINFWrite"));

        if(data != NULL && size > 0)
        {
            EPGE_DBG(("ENGAPIFFSINFWrite :file_id [%d] offset [%d] size [%d] data [0x%x]",status,file_id,offset,size,data));
            status = APIFFS_Write((const ULONG)file_id, (const ULONG)offset, (const UBYTE*)data, (const ULONG)size, 0);
            EPGE_DBG(("ENGAPIFFSINFWrite : APIFFS_Write status [%d]",status));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIFFSINFWrite : <Invalid parameter> data [0x%x] size[%d] status [%d]",data,size,status));
        }

        EPGE_EXIT_DBG(("ENGAPIFFSINFWrite"));
        return status;
    }

/* Opens the file with the given file name.
    - If create is TRUE then a new file is created and the existing file is deleted.
    - If create is FALSE, then the existing file is opened and no new file is created. If the file does not
    exist then an ERROR is returned. */
FFS_ERROR
    ENGAPIFFSINFGetFile(_in_ UBYTE *file_name, _in_ OPEN_MODE file_open_mode, _in_ ULONG file_size,
        _in_ BOOLEAN create, _out_ ULONG* file_id)
    {
        FFS_ERROR status = FFS_ERR_PARAMETER;

        EPGE_ENTRY_DBG(("ENGAPIFFSINFGetFile"));

        if(file_name != NULL && file_id != NULL)
        {
            EPGE_DBG(("ENGAPIFFSINFGetFile : file_name [%s] file_open_mode [%d] file_size [%d] create [%d]",
                                                                                file_name,file_open_mode,file_size,create));

            status = APIFFS_Open((const UBYTE*)file_name, file_open_mode, file_size, create, file_id, 0);
            EPGE_DBG(("ENGAPIFFSINFGetFile : APIFFS_Open status [%d] file_id [%d]",status,*file_id));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIFFSINFGetFile : <Invalid parameter> file_name [0x%x] file_id[0x%x] status [%d]",file_name,file_id,status));
        }

        EPGE_EXIT_DBG(("ENGAPIFFSINFWrite"));
        return status;
    }

/*Get the contents of a file identified by file_name. This function allocates memory for file data and
    returns the pointer to it.*/
UBYTE*
    ENGAPIFFSINFGetFileData(_in_ UBYTE *file_name, _out_ ULONG* size)
    {
        ULONG       file_id     = 0;
        ULONG       file_size   = 0;
        UBYTE*      data        = NULL;
        FFS_ERROR   status      = FFS_ERR_PARAMETER;

        EPGE_ENTRY_DBG(("ENGAPIFFSINFGetFileData"));

        if(file_name != NULL && size != NULL)
        {
            EPGE_DBG(("ENGAPIFFSINFGetFileData : file_name [%s]",file_name));
            status = APIFFS_Open((const UBYTE*)file_name, O_RDWR, 0, FALSE, &file_id, 0);
            EPGE_DBG(("ENGAPIFFSINFGetFileData : APIFFS_Open status [%d] file_id [%d]",status,file_id));

            if (FFS_ERR_OK == status)
            {
                status = APIFFS_GetFileSize((const ULONG) file_id, &file_size);
                EPGE_DBG(("ENGAPIFFSINFGetFileData : APIFFS_GetFileSize status [%d] file_id [%d] file_size [%d]",
                                                                                            status,file_id,file_size));
                if (FFS_ERR_OK == status)
                {
                    data = APIMalloc((size_t)file_size);
                    if(data)
                    {
                        EPGE_DBG(("ENGAPIFFSINFGetFileData: Memory allocated for size [%d] data [0x%x]",file_size,data));
                        status = APIFFS_Read(file_id, 0, data, &file_size);
                        EPGE_DBG(("ENGAPIFFSINFGetFileData : APIFFS_Read status [%d] BytesRead [%d]",status,file_size));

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
                        EPGE_FATAL_DBG(("ENGAPIFFSINFGetFileData: Failed memory allocation for size [%d]",file_size));
                    }
                    status |= APIFFS_Close(file_id);
                    EPGE_DBG(("ENGAPIFFSINFGetFileData : APIFFS_Close status [%d] file_id [%d]",status,file_id));
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIFFSINFGetFileData : <Invalid parameter> file_name [0x%x] size[0x%x]",file_name,size));
        }

        EPGE_EXIT_DBG(("ENGAPIFFSINFGetFileData"));
        return data;
    }

/* Closes the file with the given file ID */
FFS_ERROR
    ENGAPIFFSINFClose(_in_ ULONG file_id)
    {
        FFS_ERROR   status  = FFS_ERR_PARAMETER;

        EPGE_ENTRY_DBG(("ENGAPIFFSINFClose"));

        status = APIFFS_Close((const ULONG)file_id);
        EPGE_DBG(("ENGAPIFFSINFClose : APIFFS_Close status [%d] file_id [%d]",status,file_id));

        EPGE_EXIT_DBG(("ENGAPIFFSINFClose"));
        return status;
    }

FFS_ERROR ENGAPIFFSINFCreateDirectory(_in_ UBYTE *directory_name)
{
    FFS_ERROR status = FFS_ERR_PARAMETER;

    EPGE_ENTRY_DBG(("ENGAPIFFSINFCreateDirectory"));

    if (NULL != directory_name)
    {
        status = APIFFS_CreateDirectory(directory_name);
        EPGE_DBG(("ENGAPIFFSINFCreateDirectory : directory [%s] status [%d]",directory_name, status));
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIFFSINFCreateDirectory : <Invalid parameter> directory name is NULL status [%d]",status));
    }

    EPGE_EXIT_DBG(("ENGAPIFFSINFCreateDirectory"));
    return status;
}

FFS_ERROR ENGAPIFFSINFDeleteDirectory(_in_ UBYTE *directory_name)
{
    FFS_ERROR status = FFS_ERR_PARAMETER;

    EPGE_ENTRY_DBG(("ENGAPIFFSINFDeleteDirectory"));

    if (NULL != directory_name)
    {
        status = APIFFS_DeleteDirectory(directory_name);
        EPGE_DBG(("ENGAPIFFSINFDeleteDirectory : directory [%s] status [%d]",directory_name, status));
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIFFSINFDeleteDirectory : <Invalid parameter> directory name is NULL status [%d]",status));
    }

    EPGE_EXIT_DBG(("ENGAPIFFSINFDeleteDirectory"));
    return status;
}

ULONG ENGAPIFFSINFGetNumOfFiles(_in_ UBYTE *directory_name)
{
    FFS_ERROR status            = FFS_ERR_PARAMETER;
    ULONG no_of_active_files = 0;

    EPGE_ENTRY_DBG(("ENGAPIFFSINFGetNumOfFiles"));

    if (NULL != directory_name)
    {
        status = APIFFS_GetNoOfActiveFileNames(directory_name, &no_of_active_files);
        if (FFS_ERR_OK != status)
        {
            no_of_active_files = 0;
        }
        EPGE_DBG(("ENGAPIFFSINFGetNumOfFiles : directory [%s] no_of_active_files[%d] status[%d]",
                directory_name, no_of_active_files, status));
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIFFSINFGetNumOfFiles : <Invalid parameter> directory name is NULL"));
    }

    EPGE_EXIT_DBG(("ENGAPIFFSINFGetNumOfFiles"));
    return no_of_active_files;
}

FFS_ERROR ENGAPIFFSINFGetFileNames(_in_ UBYTE *directory_name, _in_out_ FFS_ACTIVE_FILES_INFO *active_file_info)
{
    FFS_ERROR status = FFS_ERR_PARAMETER;

    EPGE_ENTRY_DBG(("ENGAPIFFSINFGetFileNames"));

    if ((NULL != directory_name) && (NULL != active_file_info))
    {
        status = APIFFS_GetAllActiveFileNames(directory_name, active_file_info);
        EPGE_DBG(("ENGAPIFFSINFGetFileNames : directory [%s] status [%d] no_of_active_files[%d]",
                directory_name, status, active_file_info->no_of_active_files));
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIFFSINFGetFileNames : <Invalid parameter> directory name or active_file_info is NULL. status [%d]",status));
    }

    EPGE_EXIT_DBG(("ENGAPIFFSINFGetFileNames"));
    return status;
}


#endif /* FEATURE_FFS */

