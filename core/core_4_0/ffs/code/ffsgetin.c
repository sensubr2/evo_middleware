/****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  Flash Filing System (FFS)
*  File Name           :  ffsgetin.c
*  Author              :  Luc Kennedy-Lamb
*  Originated          :  17/08/2005
*
*  Description         :  FFS GetFileInfo
*                      :
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
* $Revision:   1.0  $$Author:   prakashk  $$Date:   Nov 02 2006 12:35:32  $
*
*****************************************************************************/

#ifdef FFS_USED

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"

/* HDI includes */
#include "hditype.h"
#include "hdiboot.h"
#include "hdiflash.h"

/* API includes */
#include "api_ffs.h"
#include "apitype.h"
#include "api_cmm.h"

/* Intermodule includes */
#include "ffs.h"

/* Intramodule includes */
#include "ffs_int.h"
#include "ffsramls.h"


/******************************************
 *
 * Constants
 *
 ******************************************/

/******************************************
 *
 * Global Variables
 *
 ******************************************/

/******************************************
 *
 * Local Variables
 *
 ******************************************/

/******************************************
 *
 * Local Functions
 *
 ******************************************/



/****************************************************************************
 *
 *  Function Name : ffs_GetFileInfo
 *  Description   : Gets information on a specific file.
 *
 *  Arguments In  : filename        Name of the file.
 *
 *  Modifies      : file_id         Receives the file_id
 *                  file_size       Receives the file size
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_PARAMETER      - Invalid parameter specified.
 *                  FFS_ERR_FILE_NOT_FOUND - File does not exist.
 *
 ******************************************************************************/
FFS_ERROR ffs_GetFileInfo(const UBYTE *filename, USHORT *file_id,
                          ULONG *file_size)
{
    FFS_ERROR                   ret = FFS_ERR_FILE_NOT_FOUND;
#ifdef FFS_READ_CACHE_ENABLE
    FFS_ACTIVE_FILES_RAM_LIST   file_Info = {0};
    MEMORY_TAG                  tag_found = NULL;
#else
    FFS_JOURNAL*                header = NULL;
#endif /*FFS_READ_CACHE_ENABLE*/

    if ((filename != 0) && (file_id != 0) && (file_size != 0))
    {
        FFS_LOG(("ffs_GetFileInfo enter Requested filename[%s]", filename));

#ifdef FFS_READ_CACHE_ENABLE
        /* Will refer only RAM list and returns the information required.Dont access the flash */
        ret = ffs_FindFileFromActiveList((USHORT)FFS_INVALID_FILE_ID, filename, &file_Info, &tag_found);
        if((ret == FFS_ERR_OK) && (tag_found != NULL))
        {
            *file_id = file_Info.file_journal.file_id;
            *file_size = file_Info.file_journal.file_length;
            FFS_LOG(("ffs_GetFileInfo-file identified file_id[%u] file_size[%u]", (*file_id), (*file_size)));

        }
#else
        FFS_LOG(("ffs_GetFileInfo reading journal"));
        /* Read the first journal */
        header = ffs_ReadJournal(TRUE);
        while (header != 0)
        {
            /* Is this a file header? */
            if (header->journal_type == FFS_JTYPE_FILE)
            {
                FFS_LOG(("ffs_GetFileInfo FFS_JTYPE_FILE"));
                /* Matching filename? */
                if (strcmp((const char*)filename, (const char*)header->file.filename) == 0)
                {
                    /* Store the file details */
                    *file_id = header->file.file_id;
                    *file_size = header->file.file_length;
                    FFS_LOG(("ffs_GetFileInfo file identified file_id[%u]", (*file_id)));
                    ret = FFS_ERR_OK;

                    break;  /* Finished */
                }
            }

            /* Read the next journal */
            header = ffs_ReadJournal(FALSE);
        }
#endif /*FFS_READ_CACHE_ENABLE*/

    }
    else
    {
        ret = FFS_ERR_PARAMETER;
    }
    FFS_LOG(("ffs_GetFileInfo exit ret[%d]", ret));
    return ret;
}


/****************************************************************************
 *
 *  Function Name : ffs_GetFileSize
 *  Description   : Gets the file size from the provided file_id.
 *
 *  Arguments In  : file_id     File identifier.
 *
 *  Modifies      : file_size   Receives the size of the file.
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_PARAMETER - Invalid parameter
 *                  FFS_ERR_FILE_NOT_FOUND - file_id is not found in FFS volume
 *
 ******************************************************************************/
FFS_ERROR ffs_GetFileSize(const USHORT file_id, ULONG *file_size)
{
    FFS_ERROR                   ret = FFS_ERR_FILE_NOT_FOUND;
#ifdef FFS_READ_CACHE_ENABLE
    FFS_ACTIVE_FILES_RAM_LIST   file_Info = {0};
    MEMORY_TAG                  tag_found = NULL;
#else
    FFS_JOURNAL*                header = NULL;
#endif /*FFS_READ_CACHE_ENABLE*/

    FFS_LOG(("ffs_GetFileSize enter Requested file_id[%u]", file_id));
    if (file_size != 0)
    {
#ifdef FFS_READ_CACHE_ENABLE
        /* Will refer only RAM list and returns the information required.Dont access the flash */
        ret = ffs_FindFileFromActiveList(file_id, NULL, &file_Info, &tag_found);
        if((ret == FFS_ERR_OK) && (tag_found != NULL))
        {
            *file_size = file_Info.file_journal.file_length;
            FFS_LOG(("ffs_GetFileSize-file identified file_size[%u]", (*file_size)));
        }
#else
        FFS_LOG(("ffs_GetFileSize reading journal"));
        /* Read the first journal */
        header = ffs_ReadJournal(TRUE);
        while (header != 0)
        {
            /* Is this a file header? */
            if (header->journal_type == FFS_JTYPE_FILE)
            {
                /* Matching file_id? */
                if (file_id == header->file.file_id)
                {
                    /* Checksum checks out? */
                    if (ffs_VerifyChecksum(header) == TRUE)
                    {
                        /* Store the file size */
                        *file_size = header->file.file_length;
                        FFS_LOG(("ffs_GetFileSize-file identified file_size[%u]", (*file_size)));
                        ret = FFS_ERR_OK;
                        break;  /* Finished */
                    }
                }
            }

            /* Read the next journal */
            header = ffs_ReadJournal(FALSE);
        }
#endif /*FFS_READ_CACHE_ENABLE*/

    }
    else
    {
        ret = FFS_ERR_PARAMETER;
    }
    FFS_LOG(("ffs_GetFileSize exit ret[%d]", ret));
    return ret;
}

/****************************************************************************
 *
 *  Function Name : ffs_GetAllActiveFileInfo
 *  Description   : This is used to get all the active file names that are matching with given dir name
 *
 *  Arguments In  : dir_name - Name of the dir that need to be look for.
 *                           ffs_active_file_info->p_active_file_names->no_of_active_files -
 *                             No of active files that need to look for.
 *                          If dir name is specified it will look for the given directory name.
 *                          If dir name is passed as NULL, it will look for the entire FFS volume.
 *                   Out ffs_active_file_info->p_active_file_names->file_name - Contains the name fo the files
 *                          that are matching with the dir name.
 *  Modifies      : ffs_active_file_info->p_active_file_names->file_name
 *
 *  Returns       : FFS_ERR_OK          Success
 *                      FFS_ERR_FILE     If Mem lock fails
 *
 ******************************************************************************/

FFS_ERROR ffs_GetAllActiveFileInfo(FFS_EVENT_STRUCT_GET_ALL_ACTIVE_FILE_INFO *active_file_info)
{
    FFS_ERROR ret = FFS_ERR_NOT_SUPPORTED;

#ifdef FFS_READ_CACHE_ENABLE
    FFS_LOG(("ffs_GetAllActiveFileInfo():START "));
    if(active_file_info->p_active_file_info != NULL)
    {
        ret = ffs_GetAllActiveFileInfofromReadCache(active_file_info->dirname, active_file_info->p_active_file_info);
    }
    else
    {
        ret = ffs_GetNoOfActiveFilesfromReadCache(active_file_info->dirname, active_file_info->ffs_no_of_active_files);
    }

    FFS_LOG(("ffs_GetAllActiveFileInfo():END status : %d ",ret));
#endif
    return ret;
}

#endif  /* FFS_USED */

