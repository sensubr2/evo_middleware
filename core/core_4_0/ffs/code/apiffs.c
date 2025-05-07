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
*  File Name           :  apiffs.c
*  Author              :  Galen Joseph
*  Originated          :  01/09/2005
*
*  Description         :  FFS API functions (called by File Manager)
*                      :  All functions post an event to the FFS_TASK.
*                         to do the actaul work. All functions with the exception
*                         of FFS_Write() are synchronous.
*                         (NB FFS_Init is implemented in ffsinit.c)
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*    $Revision:   1.1  $$Author:   mohammedn  $$Date:   Jun 22 2007 16:16:44  $
*
*****************************************************************************/

/* ANSI includes */
#include <string.h>
#include <stdio.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/*HDI Include */
#include "type.h"
#include "hditype.h"
#include "hdiboot.h"
#include "hdiflash.h"

#if defined JFFS_USED
/*HDISHIM Include*/
#include "shimflash.h"
#endif

/*API Include*/
#include "apitype.h"
#include "api_ffs.h"
#include "apiofs.h"

#include "coredbg.h"
#include "apixdbg.h"

#include "cmi_cmm.h"

/* Intermodule includes */
#include "ffs.h"

/* Intramodule Includes */
#if defined FFS_USED
#include "ffs_int.h"
#elif defined JFFS_USED
#include "jffs.h"
#endif
#include "dvbstrng.h"
#include "ofs.h"


/*********LOCAL VARIABLES *******************/

FFS_CONFIG file_data[FFS_MAX_OPEN_FILE];
typedef enum
{
  FFS_OPREAD,
  FFS_OPWRITE
}FFS_OP;

#define FFS_DIR_TERMINATED_SLASH    "/"
#define JFFS_MINIMUM_FILE_SIZE      (4)

/***********LOCAL FUNCTION DECLARATION *******/

void ffs_DataInitialise(void);
FFS_ERROR ffs_IsFileOpen(const UBYTE *filename,BOOLEAN *Is_Opened,USHORT *position);
void ffs_UpdateFileData(const UBYTE *filename,OPEN_MODE open_mode,ULONG file_id,USHORT position);
FFS_ERROR ffs_IsActionAllowed(const ULONG file_id,FFS_OP operation);
FFS_ERROR ffs_GetEmptySlot(USHORT *position);
FFS_ERROR  ffs_searchByFileID(const ULONG file_id,USHORT *position);
FFS_ERROR ffs_ConvertHDItoAPIErr(ULONG err);
FFS_ERROR jffs_CreateNewFile( ULONG *file_id,const UBYTE *filename,int open_mode,ULONG file_size);

/***********LOCAL FUNCTION DECLARATION *******/

#ifdef JFFS_USED
static FFS_ERROR JFFS_DeleteDirectory(UBYTE *dir_name);
static FFS_ERROR JFFS_DeleteAllInDirectory (UBYTE *dir_name);
static FFS_ERROR JFFS_DeleteFiles (HDISHIM_FILE_INFO *p_active_file_info,ULONG no_of_active_files);
static FFS_ERROR JFFS_DeleteSubDirs (HDISHIM_FILE_INFO *p_active_file_info, USHORT *p_subdir_info, 
                                          ULONG no_of_active_files);
#endif

#ifdef FFS_USED

/****************************************************************************
 *
 *  Function Name : FFS_Format
 *  Description   : Formats the FFS volume which destroys all file content.
 *                  Should only be called from the STB factory reset screen.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_TIMEOUT - Semaphore timed out
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *
 ******************************************************************************/
FFS_ERROR FFS_Format(void)
{
    FFS_EVENT_STRUCT_FORMAT format_event;
    FFS_ERROR ffs_err;
    FFS_ERROR post_err;

    ffs_err = ffs_WaitOnMutex(eFFS_FORMAT);
    if(ffs_err == FFS_ERR_OK)
    {
        format_event.operation = eFFS_FORMAT;
        format_event.ret       = &ffs_err;

        /* Note: It is safe to use ffs_err stack variable here as the post
         *       below is synchronous and doesn't keep the address of the
         *       variable after the post returns. */

        post_err = ffs_SyncPostOperation(&format_event, sizeof(format_event));
        if (post_err != FFS_ERR_OK)
        {
            ffs_err = post_err;
        }

        (void) ffs_ReleaseMutex(eFFS_FORMAT);
    }

    return ffs_err;
}


/****************************************************************************
 *
 *  Function Name : FFS_Open
 *  Description   : Opens an existing file or creates a new file.
 *
 *  Arguments In  : filename    Filename of the file to open.
 *                  file_size   Byte length of the file.  For new files
 *                              this is used to specify the file length.
 *                              for existing files this field is ignored.
 *                  create :If TRUE, the file is created.  If a file
 *                              already exist the error FFS_ERR_FILE_EXISTS is generated
 *                              If FALSE, the file must already exist
 *                              otherwise the error FFS_ERR_FILE_NOT_FOUND is
 *                              generated.
 *                  open_mode : indicates the open mode
 *                              O_RDONLY ,
 *                              O_WRONLY,
 *                              O_RDWR
 *                  open_flag : reserved for future use
 *
 *  Modifies      : file_id     Receives the file identifier for the file.
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FILE_NOT_FOUND - Files does not exist.
 *                  FFS_ERR_OUT_OF_SPACE - There is no room in the FFS volume.
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *                  FFS_ERR_TIMEOUT - Semaphore timed out
 *                  FFS_ERR_FILE_ALLREADY_OPENED -If file is allready opened
 *                  FFS_ERR_MAX_OPEN_FILES_REACHED -If too many files are opened(Max no. 20)
 *                  FFS_ERR_PARAMETER - Invalid parameter passed to function
 *                  FFS_ERR_FILE_EXISTS -File already exists - on file creation
 *
 *
 ******************************************************************************/
FFS_ERROR FFS_Open(const UBYTE *filename, OPEN_MODE open_mode, const ULONG file_size,
                           BOOLEAN create, USHORT *file_id, const ULONG open_flag)
{
    FFS_EVENT_STRUCT_OPEN open_event;
    FFS_ERROR ffs_err;
    FFS_ERROR post_err;
    BOOLEAN Is_Opened = FALSE;
    USHORT position = FFS_INVALID_INDEX;
    static  BOOLEAN ffs_init = FALSE;
    FFS_LOG(("FFS_Open() Enter"));

    if(ffs_init == FALSE)
    {
        ffs_DataInitialise();
        ffs_init = TRUE;
    }
    ffs_err = ffs_IsFileOpen(filename,&Is_Opened,&position);
    if(Is_Opened == FALSE)
    {
       ffs_err = ffs_GetEmptySlot(&position);
       if(ffs_err == FFS_ERR_OK)
       {
           ffs_err = ffs_WaitOnMutex(eFFS_OPEN);
           if(ffs_err == FFS_ERR_OK)
           {
               open_event.operation = eFFS_OPEN;
               open_event.filename  = (UBYTE*)filename;
               open_event.length    = file_size;
               open_event.create    = create;
               open_event.file_id   = (USHORT*) file_id;
               open_event.ret       = &ffs_err;

               /* Note: It is safe to use ffs_err stack variable here as the post
                *       below is synchronous and doesn't keep the address of the
                *       variable after the post returns. */
               post_err = ffs_SyncPostOperation(&open_event, sizeof(open_event));
               if (post_err != FFS_ERR_OK)
               {
                   ffs_err = post_err;
               }

               (void) ffs_ReleaseMutex(eFFS_OPEN);

               if(ffs_err == FFS_ERR_OK)
               {
                    ffs_UpdateFileData((UBYTE*)filename,open_mode,(ULONG)*file_id,position);
               }
            }
        }
     }
     else
     {
        return FFS_ERR_FILE_ALLREADY_OPENED;
     }

     FFS_LOG(("FFS_Open() exit return_status[%d]", ffs_err));
     return ffs_err;
}


/****************************************************************************
 *
 *  Function Name : FFS_Close
 *  Description   : Close the requested opened file
 *
 *  Arguments In  : filename    Filename of the file to open.
 *                  file_id     file identifier for the file.
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FILE_NOT_FOUND - Files does not exist.
 ******************************************************************************/

FFS_ERROR FFS_Close(const ULONG file_id)
{
    FFS_ERROR ffs_err;
    USHORT position = FFS_INVALID_INDEX;

    ffs_err  =  ffs_searchByFileID(file_id,&position);
    if(ffs_err == FFS_ERR_OK)
    {
       ffs_UpdateFileData((UBYTE*)"",O_NONE,(ULONG)(-1),position);
    }
    return ffs_err;
}

/****************************************************************************
 *
 *  Function Name : FFS_Write
 *  Description   : Writes a block of data to a file.
 *
 *  Arguments In  : file_id     The file identifier.
 *                  offset      The byte offset into the file where the data
 *                              should be written to.
 *                  data        Pointer to the data.
 *                  length      The byte length of the data block.
 *                  write_flag : Reserved for future use.
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_END_OF_FILE - Attempted to write beyond end of file.
 *                  FFS_ERR_TIMEOUT - Semaphore timed out
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *                  FFS_ERR_OPEN_MODE - Read/Write performed in wrong open mode.
 *                  FFS_ERR_FILE_NOT_FOUND - File not found
 ******************************************************************************/
FFS_ERROR FFS_Write(const USHORT file_id, const ULONG offset,
                           const UBYTE *data, const ULONG length, ULONG write_flag)
{
    FFS_ERROR ffs_err;
    FFS_LOG(("FFS_Write() enter file_id[%d]", file_id));
    ffs_err =  ffs_IsActionAllowed(file_id,FFS_OPWRITE);
    if(ffs_err == FFS_ERR_OK)
    {
        FFS_LOG(("FFS_Write() IsActionAllowed_OK"));
        ffs_err = ffs_WaitOnMutex(eFFS_WRITE);
        if(ffs_err == FFS_ERR_OK)
        {
            FFS_LOG(("ffs_WriteCache started"));
            ffs_err=ffs_WriteCache(file_id, offset, data, length);
        }
        (void) ffs_ReleaseMutex(eFFS_WRITE);
    }
    FFS_LOG(("FFS_Write() exit return_status[%d]", ffs_err));
    return ffs_err;
}

/****************************************************************************
 *
 *  Function Name : FFS_Read
 *  Description   : Reads a block of data from a file.
 *  Arguments In  : file_id     The file identifier.
 *                  offset      The byte offset into the file where the data
 *                              should be read from.
 *                  data        Pointer to the data.
 *                  length      The byte length of the data block.
 *
 *  Modifies      : length : returns the actual data read.
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FILE_ERROR - Corrupt file.
 *                  FFS_ERR_TIMEOUT - Semaphore timed out
 *                  FFS_ERR_OPEN_MODE - Read/Write performed in wrong open mode.
 ******************************************************************************/

FFS_ERROR FFS_Read(const USHORT file_id, const ULONG offset,
                          UBYTE *data,  ULONG  * length)
{
    FFS_EVENT_STRUCT_READ read_event;
    FFS_ERROR ffs_err;
    FFS_ERROR post_err;
    FFS_LOG(("FFS_Read() enter file_id[%d]", file_id));
    ffs_err =  ffs_IsActionAllowed(file_id,FFS_OPREAD);

    if(ffs_err == FFS_ERR_OK)
    {
        FFS_LOG(("FFS_Read() IsActionAllowed_OK"));
        ffs_err = ffs_WaitOnMutex(eFFS_READ);
        if(ffs_err == FFS_ERR_OK)
        {
            read_event.operation = eFFS_READ;
            read_event.file_id   = file_id;
            read_event.buffer    = (UBYTE*) data;
            read_event.offset    = offset;
            read_event.length    =  (ULONG *) length;
            read_event.ret       = &ffs_err;
            /* Note: It is safe to use ffs_err stack variable here as the post
             *       below is synchronous and doesn't keep the address of the
             *       variable after the post returns. */
            FFS_LOG(("ffs_SyncPostOperation started"));
            post_err = ffs_SyncPostOperation(&read_event, sizeof(read_event));
            if (post_err != FFS_ERR_OK)
            {
                ffs_err = post_err;
            }
            (void) ffs_ReleaseMutex(eFFS_READ);
        }
    }
    FFS_LOG(("FFS_Read() exit return_status[%d]", ffs_err));
    return ffs_err;
}

/****************************************************************************
 *
 *  Function Name : FFS_Delete
 *  Description   : Deletes a file.
 *  Arguments In  : filename    Name of the file.
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FILE_NOT_FOUND - Files does not exist.
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *                  FFS_ERR_TIMEOUT - Semaphore timed out
 *                  FFS_ERR_PARAMETER - Invalid Parameter
 ******************************************************************************/
FFS_ERROR FFS_Delete(const UBYTE *filename)
{
    FFS_EVENT_STRUCT_DELETE delete_event;
    FFS_ERROR ffs_err;
    FFS_ERROR post_err;
    BOOLEAN Is_Opened = FALSE;
    USHORT position = FFS_INVALID_INDEX;

    if(strlen((const char *)filename) < FFS_MAX_FILENAME_LENGTH)
    {
        ffs_err = ffs_WaitOnMutex(eFFS_DELETE_FILE);
        if(ffs_err == FFS_ERR_OK)
        {
            delete_event.operation = eFFS_DELETE_FILE;
            delete_event.filename  = (UBYTE*) filename;
            delete_event.ret       = &ffs_err;
            /* Note: It is safe to use ffs_err stack variable here as the post
             *       below is synchronous and doesn't keep the address of the
             *       variable after the post returns. */
            post_err = ffs_SyncPostOperation(&delete_event, sizeof(delete_event));
            if (post_err != FFS_ERR_OK)
            {
                ffs_err = post_err;
            }
            (void) ffs_ReleaseMutex(eFFS_DELETE_FILE);
        }
        if(ffs_err == FFS_ERR_OK)
        {
            ffs_IsFileOpen((UBYTE*)filename,&Is_Opened,&position);
            if(Is_Opened == TRUE)
            {
                ffs_UpdateFileData((UBYTE*)"",O_NONE,(ULONG)(-1),position);
            }
        }
    }
    else
    {
       ffs_err = FFS_ERR_PARAMETER;
    }

return ffs_err;
}


/****************************************************************************
 *
 *  Function Name : FFS_DeleteDirectory
 *  Description   : Deletes a Directory.
 *  Arguments In  : dirname    Name of the Dir.
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FILE_NOT_FOUND - Files does not exist.
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *                  FFS_ERR_TIMEOUT - Semaphore timed out
 *                  FFS_ERR_PARAMETER - Invalid Parameter
 ******************************************************************************/

FFS_ERROR FFS_DeleteDirectory(UBYTE *dirname)
{
    FFS_EVENT_STRUCT_DELETE_DIR delete_event_dir;
    FFS_ERROR ffs_err;
    FFS_ERROR post_err;

    ffs_err = ffs_WaitOnMutex(eFFS_DELETE_DIR);
    if(ffs_err == FFS_ERR_OK)
    {
        delete_event_dir.operation = eFFS_DELETE_DIR;
        delete_event_dir.dirname  = dirname;
        delete_event_dir.ret       = &ffs_err;

        /* Note: It is safe to use ffs_err stack variable here as the post
             *       below is synchronous and doesn't keep the address of the
             *       variable after the post returns. */
        post_err = ffs_SyncPostOperation(&delete_event_dir, sizeof(delete_event_dir));
        if (post_err != FFS_ERR_OK)
        {
            ffs_err = post_err;
        }
        (void) ffs_ReleaseMutex(eFFS_DELETE_DIR);
    }

    return ffs_err;
}


/****************************************************************************
 *  Function Name : FFS_GetFileInfo
 *  Description   : Gets information on a specific file.
 *                            Added for CQ83954
 *  Arguments In  : filename        Name of the file.
 *  Modifies      : file_id         Receives the file_id
 *                  file_size       Receives the file size
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_PARAMETER      - Invalid parameter specified.
 *                  FFS_ERR_FILE_NOT_FOUND - File does not exist.
 *
 ******************************************************************************/
FFS_ERROR FFS_GetFileInfo(const UBYTE *filename, USHORT *file_id,
                          ULONG *file_size)
{
    FFS_EVENT_STRUCT_GET_FILE_INFO get_file_info_event;
    FFS_ERROR ffs_err;
    FFS_ERROR post_err;

    ffs_err = ffs_WaitOnMutex(eFFS_GET_FILE_INFO);
        if (ffs_err == FFS_ERR_OK)
        {
            get_file_info_event.operation   = eFFS_GET_FILE_INFO;
            get_file_info_event.filename    = (UBYTE*)filename;
            get_file_info_event.p_file_id   = file_id;
            get_file_info_event.p_file_size = file_size;
            get_file_info_event.ret         = &ffs_err;
            /* Note: It is safe to use ffs_err stack variable here as the post
             *       below is synchronous and doesn't keep the address of the
             *       variable after the post returns. */
            post_err = ffs_SyncPostOperation(&get_file_info_event, sizeof(get_file_info_event));
            if (post_err != FFS_ERR_OK)
            {
                ffs_err = post_err;
            }
            (void)ffs_ReleaseMutex(eFFS_GET_FILE_INFO);
        }

    return ffs_err;
}

/****************************************************************************
 *  Function Name : FFS_GetFileSize
 *  Description   : Gets the file size from the provided file_id.
 *                  Added for CQ84053
 *  Arguments In  : file_id     File identifier.
 *  Modifies      : file_size   Receives the size of the file.
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_PARAMETER - Invalid parameter
 *                  FFS_ERR_FILE_NOT_FOUND - file_id is not found in FFS volume
  ******************************************************************************/
FFS_ERROR FFS_GetFileSize(const USHORT file_id, ULONG *file_size)
{
    FFS_EVENT_STRUCT_GET_FILE_SIZE get_file_size_event;
    FFS_ERROR ffs_err;
    FFS_ERROR post_err;

    ffs_err = ffs_WaitOnMutex(eFFS_GET_FILE_SIZE);
    if (ffs_err == FFS_ERR_OK)
    {
        get_file_size_event.operation   = eFFS_GET_FILE_SIZE;
        get_file_size_event.file_id     = file_id;
        get_file_size_event.p_file_size = file_size;
        get_file_size_event.ret         = &ffs_err;
        /* Note: It is safe to use ffs_err stack variable here as the post
         *       below is synchronous and doesn't keep the address of the
         *       variable after the post returns. */
        post_err = ffs_SyncPostOperation(&get_file_size_event, sizeof(get_file_size_event));
        if (post_err != FFS_ERR_OK)
        {
            ffs_err = post_err;
        }
        (void)ffs_ReleaseMutex(eFFS_GET_FILE_SIZE);
    }
    return ffs_err;
}

/****************************************************************************
 *
 *  Function Name : FFS_GetActiveFileInfo
 *  Description   : This is used to get all the no of active files and its file names that are
 *                       matching with given dir name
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

FFS_ERROR FFS_GetActiveFileInfo( UBYTE *dir_name, ULONG *no_of_active_files,FFS_ACTIVE_FILES_INFO *ffs_active_file_info)
{
    FFS_EVENT_STRUCT_GET_ALL_ACTIVE_FILE_INFO get_all_active_file_info;
    FFS_ERROR ffs_err;
    FFS_ERROR post_err;

    ffs_err = ffs_WaitOnMutex(eFFS_GET_ALL_ACTIVE_FILE_INFO);
    if(ffs_err == FFS_ERR_OK)
    {
        get_all_active_file_info.operation = eFFS_GET_ALL_ACTIVE_FILE_INFO;
        get_all_active_file_info.ffs_no_of_active_files = no_of_active_files;
        get_all_active_file_info.dirname  = dir_name;
        get_all_active_file_info.p_active_file_info  = ffs_active_file_info;
        get_all_active_file_info.ret       = &ffs_err;

        /* Note: It is safe to use ffs_err stack variable here as the post
             *       below is synchronous and doesn't keep the address of the
             *       variable after the post returns. */

        post_err = ffs_SyncPostOperation(&get_all_active_file_info, sizeof(get_all_active_file_info));
        if (post_err != FFS_ERR_OK)
        {
            ffs_err = post_err;
        }

        (void) ffs_ReleaseMutex(eFFS_GET_ALL_ACTIVE_FILE_INFO);
    }

    return ffs_err;
}

#endif /*FFS_USED*/


#ifdef JFFS_USED

/***********************************************
*    JFFS
************************************************/
/****************************************************************************
 *  Function Name : JFFS_GetFileSize
 *  Description   : Gets the file size from the provided file_id.
 *  Arguments In  : file_id     File identifier.
 *  Modifies      : file_size   Receives the size of the file.
 *  Returns       : FFS_ERR_OK
 *                : FFS_ERR_FILE_NOT_FOUND - file_id is not found in FFS volume
 *                : FFS_ERR_PARAMETER      - Invalid parameter specified.
 ******************************************************************************/
FFS_ERROR JFFS_GetFileSize(const ULONG file_id, ULONG *file_size)
{
    HDI_STATUS status = OK;
    FFS_ERROR ffs_err;

    status = HDISHIM_FlashFileGetSize(file_id,file_size);
    ffs_err =  ffs_ConvertHDItoAPIErr(status);

    return ffs_err;
}

/****************************************************************************
 *  Function Name : JFFS_Open
 *  Description   : Opens an existing file or creates a new file.
 *  Arguments In  : filename    Filename of the file to open.
 *                  file_size   Byte length of the file.  For new files
 *                              this is used to specify the file length.
 *                              for existing files this field is ignored.
 *                  create  If TRUE, the file is created.  If a file
 *                              already exists with the same name error FFS_ERR_FILE_EXISTS is
 *                              generated..
 *                              If FALSE, the file must already exist
 *                              otherwise the error FFS_ERR_FILE_NOT_FOUND is
 *                              generated.
 *                  open_mode : indicates the open mode
 *                  O_RDONLY ,
 *                  O_WRONLY,
 *                  O_RDWR
 *  Modifies      : file_id     Receives the file identifier for the file.
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FILE_NOT_FOUND - Files does not exist.
 *                  FFS_ERR_OUT_OF_SPACE - There is no spae on flash Device.
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *                  FFS_ERR_FILE_ALLREADY_OPENED -If file is allready opened
 *                  FFS_ERR_MAX_OPEN_FILES_REACHED -If too many files are opened(Max no. 20)
 *                  FFS_ERR_PARAMETER - Invalid parameter passed to function
 *                  FFS_ERR_FILE_EXISTS -File already exists - on file creation
 ******************************************************************************/

FFS_ERROR JFFS_Open(const UBYTE *filename,OPEN_MODE open_mode,const ULONG file_size, BOOLEAN create, ULONG *file_id)
{
    HDI_STATUS  status      = OK;
    FFS_ERROR   ffs_err     = FFS_ERR_OK;
    int   opn_mode = 0, open_md = (int)open_mode;
    BOOLEAN     Is_Opened   = FALSE;
    USHORT      position    = FFS_INVALID_INDEX;

    static  BOOLEAN ffs_init = FALSE;

    if ((filename == NULL) || (filename[0] == '\0')
        ||(file_id == NULL)
        || ((strlen((const char*)filename) ) >= FFS_MAX_FILENAME_LENGTH))
    {
        ffs_err = FFS_ERR_PARAMETER;
    }
    else
    {
        if(ffs_init == FALSE)
        {
            ffs_DataInitialise();
            ffs_init = TRUE;
        }
        /*check is  file is allready opened ? */
        ffs_err = ffs_IsFileOpen((UBYTE*)filename,&Is_Opened,&position);

        if(Is_Opened == FALSE)
        {
            /*At the max only 20 files can be opened */
            ffs_err = ffs_GetEmptySlot(&position);
            if(ffs_err == FFS_ERR_OK)
            {
                if(create == TRUE)
                {
                    /*CQ:1143907*/
                    if(open_mode == O_RDONLY)
                    {
                        open_md = ConvertOpenFlags((int)O_RDWR);
                    }
                    else
                    {
                        open_md = ConvertOpenFlags((int)open_mode);
                    }
                    open_md |= ConvertOpenFlags(O_CREAT);
                    /* CQ 1262572 */
                    opn_mode = ConvertOpenFlags((int)O_RDONLY);
                    status = HDISHIM_FlashFileOpen(filename, opn_mode, FALSE,file_id,S_IRUSR);
                    ffs_err = ffs_ConvertHDItoAPIErr(status);
                    if(ffs_err == FFS_ERR_FILE_NOT_FOUND)
                    {
              
                        ffs_err = jffs_CreateNewFile(file_id,(UBYTE*)filename,open_md,file_size);
                    }
                    /* CQ 1262572 */
                    else 
                    {
                        COREFFS_Close(*file_id);
                        /* CQ 1707798 */
                        ffs_err = FFS_ERR_FILE_EXISTS;
                    }
                }
                else
                {
                    /*CQ:1143907*/
                    open_md = ConvertOpenFlags((int)open_mode);
                
                    status = HDISHIM_FlashFileOpen(filename, open_md,create,file_id,S_IRWXU);
                    ffs_err = ffs_ConvertHDItoAPIErr(status);
                }
            }
        }
        else
        {
            ffs_err = FFS_ERR_FILE_ALLREADY_OPENED;
        }

        if(ffs_err == FFS_ERR_OK) 
        {
            ffs_UpdateFileData((UBYTE*)filename,open_mode,(ULONG)*file_id,position);
        }
    }

return ffs_err;
}


/****************************************************************************
 *  Function Name : JFFS_Close
 *  Description   : Close the requested opened file
 *  Arguments In  : file_id     Receives the file identifier for the file.
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FILE_NOT_FOUND - Files does not exist.
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 ******************************************************************************/
FFS_ERROR JFFS_Close(const ULONG file_id)
{
    HDI_STATUS status = OK;
    FFS_ERROR ffs_err;
    USHORT position = FFS_INVALID_INDEX;

    ffs_err  =  ffs_searchByFileID(file_id,&position);
    if(ffs_err == FFS_ERR_OK)
    {
        status =  HDISHIM_FlashFileClose(file_id);
        ffs_err =  ffs_ConvertHDItoAPIErr(status);
        if(ffs_err == FFS_ERR_OK)
        {
            ffs_UpdateFileData((UBYTE*)"",O_NONE,FFS_INVALID_FILE_ID,position);
        }
    }

    return ffs_err;
}


/****************************************************************************
 *  Function Name : JFFS_Write
 *  Description   : Writes a block of data to a file.
 *  Arguments In  : file_id     The file identifier.
 *                  offset      The byte offset into the file where the data
 *                              should be written to.
 *                  data        Pointer to the data.
 *                  length      The byte length of the data block.
 *                  whence      Seeking position
 *  Modifies      :
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FILE_NOT_FOUND - File not found
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *                  FFS_ERR_PARAMETER - Parameter Error
 *                  FFS_ERR_OUT_OF_SPACE -Out of storage space
 *                  FFS_ERR_OPEN_MODE - Read/Write performed in wrong open mode.
 *                  FFS_ERR_END_OF_FILE -Write beyond the end of file attempted
 ******************************************************************************/
FFS_ERROR JFFS_Write(const ULONG file_id, const ULONG offset,
                           const UBYTE *data, const ULONG length,SHORT whence)
{
    HDI_STATUS status = OK;
    FFS_ERROR ffs_err;
    ULONG file_size    ;

    ffs_err = ffs_IsActionAllowed(file_id,FFS_OPWRITE);
    if(ffs_err == (FFS_ERROR)FFS_ERR_OK)
    {
        ffs_err = JFFS_GetFileSize(file_id,&file_size);
        if(ffs_err == (FFS_ERROR)FFS_ERR_OK)
        {
            if((offset + length)<=file_size)
            {
                status = HDISHIM_FlashFileWrite(file_id,offset,data, length,SEEK_SET);
                ffs_err =  ffs_ConvertHDItoAPIErr(status);
            }
            else
            {
                ffs_err = FFS_ERR_END_OF_FILE;
            }
        }
    }

    return ffs_err;
}

/****************************************************************************
 *
 *  Function Name : JFFS_Read
 *  Description   : Reads a block of data from a file.
 *  Arguments In  : file_id     The file identifier.
 *                  offset      The byte offset into the file where the data
 *                              should be read from.
 *                  data        Pointer to the data.
 *                  length      The byte length of the data block.
 *  Modifies      : length :    returns the actual data read.
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *                  FFS_ERR_FILE_NOT_FOUND - File Not found
 *                  FFS_ERR_PARAMETER - Parameter Error
 *                  FFS_ERR_OPEN_MODE - Read/Write performed in wrong open mode.
 ******************************************************************************/
FFS_ERROR JFFS_Read(const ULONG file_id, const ULONG offset,
                          UBYTE *data,  ULONG  * length)
{
     HDI_STATUS status = OK;
     FFS_ERROR ffs_err;
     ULONG file_size;

     ffs_err =  ffs_IsActionAllowed(file_id,FFS_OPREAD);

     if(ffs_err == FFS_ERR_OK)
     {
         ffs_err = JFFS_GetFileSize(file_id,&file_size);
         if(ffs_err == FFS_ERR_OK)
         {
            if((offset +(* length))<=file_size)
            {
               status =  HDISHIM_FlashFileRead(file_id, offset,data,length, SEEK_SET);
                 ffs_err =  ffs_ConvertHDItoAPIErr(status);
            }
            else
            {
              ffs_err = FFS_ERR_PARAMETER;
            }
         }
      }

   return ffs_err;
}

/****************************************************************************
 *  Function Name : JFFS_Delete
 *  Description   : Deletes a file.
 *  Arguments In  : filename    Name of the file.
 *  Modifies      :
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FILE_NOT_FOUND - Files does not exist.
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *                  FFS_ERR_PARAMETER -Invalide Parameter
 ******************************************************************************/
FFS_ERROR JFFS_Delete(const UBYTE *filename)
{
    HDI_STATUS status = OK;
    FFS_ERROR ffs_err = FFS_ERR_OK;
    BOOLEAN Is_Opened = FALSE;
    USHORT position = FFS_INVALID_INDEX;

    if((0 != filename) && ('\0' != filename[0]) && 
       (strlen((const char *)filename) < FFS_MAX_FILENAME_LENGTH)
      )
    {
        ffs_IsFileOpen((UBYTE*)filename,&Is_Opened,&position);

        if(Is_Opened == TRUE)
        {
            /* Force Close the file*/
            (void)HDISHIM_FlashFileClose(file_data[position].file_id);

            JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"JFFS_Delete()",
            " File %s is opened, so do FORCE close",filename));

            ffs_UpdateFileData((UBYTE*)"",O_NONE,FFS_INVALID_FILE_ID,position);
        }

        status = HDISHIM_FlashFileDelete(filename);

        if(FFS_ERR_OK != (FFS_ERROR)status)
        {
            /* File Deletion Failed. */
            ffs_err = ffs_ConvertHDItoAPIErr(status);
            JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"JFFS_Delete()"," HDISHIM_FlashFileDelete failed for file %s : ffs err : 0x%x status : 0x%x",
            filename,ffs_err, status));
        }
    }
    else
    {
    ffs_err = FFS_ERR_PARAMETER;
    }

    return ffs_err;
}
/****************************************************************************
 *  Function Name : JFFS_GetFileInfo
 *  Description   : Gets information of any open file
 *  Arguments In  : filename        Name of the file.
 *  Modifies      : file_id         Receives the file_id
 *                         file_size       Receives the file size
 *  Returns       : FFS_ERR_OK
 *                : FFS_ERR_PARAMETER      - Invalid parameter specified.
 *                : FFS_ERR_FILE_NOT_FOUND - File does not exist
 ******************************************************************************/

FFS_ERROR JFFS_GetFileInfo(const UBYTE *filename, ULONG *file_id,ULONG *file_size)
{
  FFS_ERROR ffs_err ;
  BOOLEAN Is_Opened = FALSE;
  USHORT position = FFS_INVALID_INDEX;

  if ((filename == NULL) || (filename[0] == '\0')
     ||(file_id == NULL)
     || ((strlen((const char*)filename) ) >= FFS_MAX_FILENAME_LENGTH))
    {
        ffs_err = FFS_ERR_PARAMETER;
    }
  else
  {
      ffs_IsFileOpen((UBYTE*)filename,& Is_Opened,& position);
     if(Is_Opened == TRUE)
     {
        *file_id = file_data[position].file_id;
          ffs_err = JFFS_GetFileSize((const ULONG)*file_id,file_size);
     }
     else
     {
        ffs_err = FFS_ERR_FILE_NOT_FOUND;
     }
  }

 return ffs_err;
}
/****************************************************************************
 *  Function Name : JFFS_CreateDirectory
 *  Description   : Deletes a directory in the flash file system.
 *  Arguments In  : dir_name : Name of the directory to be given.
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_PARAMETER - If invalid parameter is passed.
 *                  FFS_ERR_NOT_A_DIR - given pathname is not a directory
 *                  FFS_ERR_ACCESS_DENIED - if there is no enough permission given to application to create the directory
 *                  FFS_ERR_DIR_PATH_NOT_FOUND - One of the directory / subdirectory in the given path name - is not found.
 *                  FFS_ERR_DIR_IS_NOT_EMPTY - One or more files in the directory are not yet deleted
 *                  FFS_ERR_DIR_BUSY - Directory is in use by application or system
 *                  FFS_ERR_FLASH_FAILED - failure in flash programming / flash write / any other failures
 ******************************************************************************/
FFS_ERROR JFFS_CreateDirectory(UBYTE *dir_name)
{

    FFS_ERROR ffs_err = FFS_ERR_PARAMETER;
    HDI_STATUS status = OK;

    if((NULL != dir_name) && ('\0' != dir_name[0]))
    {
        status = HDISHIM_FlashCreateDirectory((char *)dir_name, S_IRWXU);
        ffs_err = ffs_ConvertHDItoAPIErr(status);
    }

    return ffs_err;
}
/****************************************************************************
 *  Function Name : JFFS_GetActiveFileInfo
 *  Description   : Deletes a directory in the flash file system.
 *  Arguments In  : dir_name : Name of the directory to be given.
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_PARAMETER - If invalid parameter is passed.
 *                  FFS_ERR_NOT_A_DIR - given pathname is not a directory
 *                  FFS_ERR_ACCESS_DENIED - if there is no enough permission given to application to create the directory
 *                  FFS_ERR_DIR_PATH_NOT_FOUND - One of the directory / subdirectory in the given path name - is not found.
 *                  FFS_ERR_DIR_IS_NOT_EMPTY - One or more files in the directory are not yet deleted
 *                  FFS_ERR_DIR_BUSY - Directory is in use by application or system
 *                  FFS_ERR_FLASH_FAILED - failure in flash programming / flash write / any other failures
 ******************************************************************************/

FFS_ERROR JFFS_GetNoOfActiveFiles( UBYTE *dir_name, ULONG *no_of_active_files)
{
    FFS_ERROR ffs_err = FFS_ERR_OK;
    HDI_STATUS status = OK;

    status = HDISHIM_FlashGetNoOfFiles((char *)dir_name,no_of_active_files);

    if(OK != status)
    {
        ffs_err = ffs_ConvertHDItoAPIErr(status);

    }

    JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"JFFS_GetNoOfActiveFiles"," no_of_files:%lu",*no_of_active_files ));

    return ffs_err;
}

/****************************************************************************
 *  Function Name : JFFS_GetActiveFileInfo
 *  Description   : Deletes a directory in the flash file system.
 *  Arguments In  : dir_name : Name of the directory to be given.
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_PARAMETER - If invalid parameter is passed.
 *                  FFS_ERR_NOT_A_DIR - given pathname is not a directory
 *                  FFS_ERR_ACCESS_DENIED - if there is no enough permission given to application to create the directory
 *                  FFS_ERR_DIR_PATH_NOT_FOUND - One of the directory / subdirectory in the given path name - is not found.
 *                  FFS_ERR_DIR_IS_NOT_EMPTY - One or more files in the directory are not yet deleted
 *                  FFS_ERR_DIR_BUSY - Directory is in use by application or system
 *                  FFS_ERR_FLASH_FAILED - failure in flash programming / flash write / any other failures
 ******************************************************************************/

FFS_ERROR JFFS_GetActiveFileNames( UBYTE *dir_name, FFS_ACTIVE_FILES_INFO *ffs_active_file_info)
{
    HDISHIM_FILE_INFO *p_active_file_info = NULL;
    FFS_ERROR   ffs_err = FFS_ERR_OK;
    HDI_STATUS  status = OK;
    MEMORY_TAG  mem_tag = NULL;
    ULONG       file_index = 0;

    do
    {
        status = CMIMemoryRequest(&mem_tag, NO_DISCARD, ((ffs_active_file_info->no_of_active_files) *sizeof(HDISHIM_FILE_INFO)));

        if(OK != status)
        {
            JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"JFFS_GetActiveFileNames()"," Mem allocation failed"));
            ffs_err = FFS_ERR_FILE;
            break;
        }

        status = CMIMemoryLock(mem_tag, (void **)&p_active_file_info);
        if (status != OK)
        {
            JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"JFFS_GetActiveFileNames()"," Mem Lock is failed"));
            ffs_err = FFS_ERR_FILE;
            break;
        }

        memset(p_active_file_info, 0x00 , ((ffs_active_file_info->no_of_active_files) * sizeof(HDISHIM_FILE_INFO)));
        status = HDISHIM_FlashGetFiles((char *)dir_name, p_active_file_info, ffs_active_file_info->no_of_active_files);
        if(OK != status)
        {
            ffs_err = ffs_ConvertHDItoAPIErr(status);
            JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"JFFS_GetActiveFileNames()"," HDISHIM_FlashGetFiles failed  : ffs err : 0x%x ",ffs_err));
            break;
        }

        for(file_index = 0 ; file_index < ffs_active_file_info->no_of_active_files; file_index++)
        {

            snprintf((char *)ffs_active_file_info->p_active_file_names[file_index].file_name,
                     FFS_MAX_FILENAME_LENGTH,"%s%s",p_active_file_info[file_index].name,
                     (p_active_file_info[file_index].type == HDISHIM_TYPE_DIRECTORY)?FFS_DIR_TERMINATED_SLASH:"");

            JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"JFFS_GetActiveFileNames()"," index : %d file name : %s ",
                file_index, ffs_active_file_info->p_active_file_names[file_index].file_name));
        }
    }while(0);

    if (NULL != p_active_file_info)
    {
        (void)CMIMemoryUnlock(mem_tag);
        p_active_file_info = NULL;
    }

    if (NULL != mem_tag)
    {
        (void)CMIMemoryRelease(&mem_tag);
        mem_tag = NULL;
    }

    JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"JFFS_GetActiveFileNames()"," END : [%d]",ffs_err));
    return ffs_err;
}

/****************************************************************************
 *  Function Name : JFFS_DeleteDirectory
 *  Description   : Deletes a directory in the flash file system.
 *  Arguments In  : dir_name : Name of the directory to be given.
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_PARAMETER - If invalid parameter is passed.
 *                  FFS_ERR_NOT_A_DIR - given pathname is not a directory
 *                  FFS_ERR_ACCESS_DENIED - if there is no enough permission given to application to create the directory
 *                  FFS_ERR_DIR_PATH_NOT_FOUND - One of the directory / subdirectory in the given path name - is not found.
 *                  FFS_ERR_DIR_IS_NOT_EMPTY - One or more files in the directory are not yet deleted
 *                  FFS_ERR_DIR_BUSY - Directory is in use by application or system
 *                  FFS_ERR_FLASH_FAILED - failure in flash programming / flash write / any other failures
 ******************************************************************************/
static FFS_ERROR JFFS_DeleteDirectory(UBYTE *orig_dir_name)
{
    FFS_ERROR ffs_err = FFS_ERR_OK;
    HDI_STATUS status = OK;
    UBYTE       *dir_name = NULL;

    JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"JFFS_DeleteDirectory()"," START : dir_name %s ", orig_dir_name));

    /* this part of code is to delete the parent dir "/" 
            * if '\' is give as input param, we should pass dir name as NULL to get the no of files and file names 
            * HDISHIM_FlashGetNoOfFiles and HDISHIM_FlashGetFiles */
    if((orig_dir_name[0] != '/') && (strlen((const char *)orig_dir_name) != 1))
    {
        dir_name = orig_dir_name;        
        JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "JFFS_DeleteDirectory()"," Deleting non-root directory of FFS %s", dir_name));
    }
    
    ffs_err = JFFS_DeleteAllInDirectory(dir_name);
    if(FFS_ERR_OK == ffs_err)
    {
        if(dir_name != NULL)
        {
            status = HDISHIM_FlashDeleteDirectory((char *)dir_name);
        }    
    }

    if(OK != status)
    {
        ffs_err = ffs_ConvertHDItoAPIErr(status);
    }

    JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"JFFS_DeleteDirectory()"," END ffs err : %d status : 0x%x ", ffs_err, status));
    return ffs_err;
}

/****************************************************************************
 *  Function Name : JFFS_DeleteAllInDirectory
 *  Description   : Deletes the tree under a given directory in the JFFS.
 *  Arguments In  : dir_name : Name of the directory to be deleted.
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_PARAMETER - If invalid parameter is passed.
 *                  FFS_ERR_NOT_A_DIR - given pathname is not a directory
 *                  FFS_ERR_ACCESS_DENIED - if there is no enough permission given to application to create the directory
 *                  FFS_ERR_DIR_PATH_NOT_FOUND - One of the directory / subdirectory in the given path name - is not found.
 *                  FFS_ERR_DIR_IS_NOT_EMPTY - One or more files in the directory are not yet deleted
 *                  FFS_ERR_DIR_BUSY - Directory is in use by application or system
 *                  FFS_ERR_FLASH_FAILED - failure in flash programming / flash write / any other failures
 ******************************************************************************/
static FFS_ERROR JFFS_DeleteAllInDirectory (UBYTE *dir_name)
{

    HDISHIM_FILE_INFO   *p_active_file_info = NULL;
    USHORT              *p_subdir_info = NULL;
    MEMORY_TAG          tag_active_file_info = NULL;
    MEMORY_TAG          tag_subdir_info = NULL;
    FFS_ERROR   ffs_err = FFS_ERR_OK;
    HDI_STATUS  status = OK;
    ULONG       no_of_active_files = 0;

    JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "JFFS_DeleteAllInDirectory()"," dir name : %s", dir_name));
    do
    {
        /* Get the number of files and directories present in the given directory. */
        status = HDISHIM_FlashGetNoOfFiles((char *)dir_name,&no_of_active_files);

        if(OK != status)
        {
            ffs_err = ffs_ConvertHDItoAPIErr(status);
            JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"JFFS_DeleteAllInDirectory()","HDISHIM_FlashGetNoOfFiles(): FAILED with HDI err : 0x%X FFS : 0x%X",
                        status,
                        ffs_err));
            break;
        }

        if(0 == no_of_active_files)
        {
            /* Should not return error here - this is the case used to delete empty parent directory which doesn't have any subdirs or files*/
            JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"JFFS_DeleteAllInDirectory()","Empty Directory"));
            break;
        }

        status = CMIMemoryRequest(&tag_active_file_info, NO_DISCARD, (no_of_active_files * sizeof(HDISHIM_FILE_INFO)));

        if(OK != status)
        {
            JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"JFFS_DeleteAllInDirectory()"," CMM failed to allocate %u",
                    (no_of_active_files * sizeof(HDISHIM_FILE_INFO))));
            ffs_err = FFS_ERR_DIR_IS_NOT_EMPTY;
            break;
        }

        status = CMIMemoryLock(tag_active_file_info, (void **)&p_active_file_info);
        if (status != OK)
        {
            JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"JFFS_DeleteAllInDirectory()"," Mem Lock is failed"));
            ffs_err = FFS_ERR_DIR_IS_NOT_EMPTY;
            break;
        }

        memset(p_active_file_info, 0x00, (no_of_active_files * sizeof(HDISHIM_FILE_INFO)));
        /* Get the file list. */
        status = HDISHIM_FlashGetFiles((char *)dir_name,p_active_file_info,no_of_active_files);

        if(OK != status)
        {
            ffs_err = ffs_ConvertHDItoAPIErr(status);
            JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"JFFS_DeleteAllInDirectory()"," HDISHIM_FlashGetFiles() FAILED with HDI: 0x%X, FFS 0x%X",
                    status,
                    ffs_err));
            break;
        }

        JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"JFFS_DeleteAllInDirectory()"," no_of_active_files [%d]",no_of_active_files));
        /* Delete all the files in the tree first. */
        ffs_err = JFFS_DeleteFiles(p_active_file_info, no_of_active_files);
        if (FFS_ERR_OK != ffs_err)
        {
            JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"JFFS_DeleteAllInDirectory()"," File deletion FAILED!"));
            break;
        }

        status = CMIMemoryRequest(&tag_subdir_info, NO_DISCARD, (no_of_active_files * sizeof(USHORT)));

        if(OK != status)
        {
            JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"JFFS_DeleteAllInDirectory()"," Mem allocation failed"));
            ffs_err = FFS_ERR_DIR_IS_NOT_EMPTY;
            break;
        }

        status = CMIMemoryLock(tag_subdir_info, (void **)&p_subdir_info);
        if (status != OK)
        {
            JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"JFFS_DeleteAllInDirectory()"," Mem Lock is failed"));
            ffs_err = FFS_ERR_DIR_IS_NOT_EMPTY;
            break;
        }

        memset(p_subdir_info, 0x00, (no_of_active_files * sizeof(USHORT)));
        /* Delete all the sub-directories. */
        ffs_err = JFFS_DeleteSubDirs(p_active_file_info, p_subdir_info, no_of_active_files);

        if (FFS_ERR_OK != ffs_err)
        {
            JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"JFFS_DeleteAllInDirectory()"," File deletion failed or no of dirs count is zero"));
            break;
        }
    } while (0);

    if (NULL != p_active_file_info)
    {
        (void)CMIMemoryUnlock(tag_active_file_info);
        p_active_file_info  = NULL;
    }

    if (NULL != tag_active_file_info)
    {
        (void)CMIMemoryRelease(&tag_active_file_info);
        tag_active_file_info = NULL;
    }

    if (NULL != p_subdir_info)
    {
        (void)CMIMemoryUnlock(tag_subdir_info);
        p_subdir_info   = NULL;
    }

    if (NULL != tag_subdir_info)
    {
        (void)CMIMemoryRelease(&tag_subdir_info);
        tag_subdir_info = NULL;
    }

    JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"JFFS_DeleteAllInDirectory()"," END : [%d]",ffs_err));

    return ffs_err;
}

/****************************************************************************
 *  Function Name : JFFS_DeleteFiles
 *  Description   : Deletes only the files from the list given by SHIM.
 *  Arguments In  : p_active_file_info : Contains Abolute path of Dir / File present inside the given dir name
 *                   In  : no_of_active_files : No of active files present in given dir
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_PARAMETER - If invalid parameter is passed.
 *                  FFS_ERR_NOT_A_DIR - given pathname is not a directory
 *                  FFS_ERR_ACCESS_DENIED - if there is no enough permission given to application to create the directory
 *                  FFS_ERR_DIR_PATH_NOT_FOUND - One of the directory / subdirectory in the given path name - is not found.
 *                  FFS_ERR_DIR_IS_NOT_EMPTY - One or more files in the directory are not yet deleted
 *                  FFS_ERR_DIR_BUSY - Directory is in use by application or system
 *                  FFS_ERR_FLASH_FAILED - failure in flash programming / flash write / any other failures
 ******************************************************************************/

static FFS_ERROR JFFS_DeleteFiles (HDISHIM_FILE_INFO *p_active_file_info,ULONG no_of_active_files)
{
    FFS_ERROR ffs_err = FFS_ERR_OK;
    HDI_STATUS status = OK;
    ULONG file_index = 0;
    BOOLEAN Is_Opened = FALSE;
    USHORT position = FFS_INVALID_INDEX;

    for(file_index = 0; file_index < no_of_active_files; file_index++)
    {
        if(p_active_file_info[file_index].type == HDISHIM_TYPE_FILE)
        {
            if((strlen((const char *)p_active_file_info[file_index].name) < FFS_MAX_FILENAME_LENGTH)
                && (p_active_file_info[file_index].name[0] != '\0'))
            {
                /* Check if the file is opened. */
                ffs_IsFileOpen((UBYTE*)p_active_file_info[file_index].name,&Is_Opened, &position);
                if(Is_Opened == TRUE)
                {
                   JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"JFFS_DeleteFiles()","Force closing the file : %s ", p_active_file_info[file_index].name));
                   /* Force Close the file*/
                   (void)HDISHIM_FlashFileClose(file_data[position].file_id);

                    ffs_UpdateFileData((UBYTE*)"",O_NONE,FFS_INVALID_FILE_ID,position);
                }

                JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"JFFS_DeleteFiles()","Deleting file : %s file index : %d", p_active_file_info[file_index].name, file_index));
                /* Delete the file */
                status = HDISHIM_FlashFileDelete((const UBYTE *)p_active_file_info[file_index].name);
                if(FFS_ERR_OK != (FFS_ERROR)status)
                {
                    /* File Deletion Failed. */
                    ffs_err = ffs_ConvertHDItoAPIErr(status);
                    JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"JFFS_DeleteFiles()"," HDISHIM_FlashFileDelete failed for file %s : file index : %d ffs err : 0x%x status : 0x%x",
                            p_active_file_info[file_index].name,file_index,ffs_err, status));
                    break;
                }
            }
            else
            {
                ffs_err = FFS_ERR_PARAMETER;
                JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"JFFS_DeleteFiles()"," PARAMETER ERROR"));
                break;
            }
        }
    }

    return ffs_err;
}

/****************************************************************************
 *  Function Name : JFFS_DeleteSubDirs
 *  Description   : Deletes only the directories from the list given by SHIM.
 *  Arguments In  : p_active_file_info : Contains Abolute path of Dir / File present inside the given dir name
 *                   In / Out :  p_subdir_info : Index to have sorted no of dir  entries in a dir path
 *                   In  : no_of_active_files : No of active files present in given dir
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_PARAMETER - If invalid parameter is passed.
 *                  FFS_ERR_NOT_A_DIR - given pathname is not a directory
 *                  FFS_ERR_ACCESS_DENIED - if there is no enough permission given to application to create the directory
 *                  FFS_ERR_DIR_PATH_NOT_FOUND - One of the directory / subdirectory in the given path name - is not found.
 *                  FFS_ERR_DIR_IS_NOT_EMPTY - One or more files in the directory are not yet deleted
 *                  FFS_ERR_DIR_BUSY - Directory is in use by application or system
 *                  FFS_ERR_FLASH_FAILED - failure in flash programming / flash write / any other failures
 ******************************************************************************/

static FFS_ERROR JFFS_DeleteSubDirs (HDISHIM_FILE_INFO *p_active_file_info, USHORT *p_subdir_info, ULONG no_of_active_files)
{
    FFS_ERROR ffs_err = FFS_ERR_OK;
    HDI_STATUS status = OK;
    ULONG file_index = 0;
    ULONG temp_index_i = 0;
    UBYTE *temp_dir_ptr = NULL;
    USHORT deepest_dir = 0;

    /* step 1 - find the no of sub dirs in all given dir path */
    for(file_index = 0; (ffs_err == FFS_ERR_OK) && (file_index < no_of_active_files); file_index++)
    {
        p_subdir_info[file_index] = 0;
        if(p_active_file_info[file_index].type == HDISHIM_TYPE_DIRECTORY)
        {
            temp_dir_ptr = (UBYTE *)(p_active_file_info[file_index].name);
            while(TRUE)
            {
                temp_dir_ptr = (UBYTE *)strchr((char *)temp_dir_ptr, '/');

                /* Check whether the location is valid */
                if((temp_dir_ptr != NULL) && (((ULONG)(temp_dir_ptr) - (ULONG)(p_active_file_info[file_index].name)) > FFS_MAX_FILENAME_LENGTH))
                {
                    JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"JFFS_DeleteSubDirs()",
                        "ERROR! Some problem in dir path: directory depth exceeded max file name length"));
                    ffs_err = FFS_ERR_DIR_PATH_NOT_FOUND;
                    break;
                }

                /* Increment the tree depth for the directory. */
                ++p_subdir_info[file_index];

                if (NULL == temp_dir_ptr)
                {
                    break;
                }

                /* Search for the next sub directory. */
                ++temp_dir_ptr;
            }
        }
    }

    /* step 2 - sort (selection ) based on no of sub dirs */
    if(ffs_err == FFS_ERR_OK)
    {
        for(file_index = 0; file_index < no_of_active_files; file_index++)
        {
            /* Assume the first entry is the deepest directory in the list. */
            deepest_dir = 0;
            for(temp_index_i = 1; temp_index_i < no_of_active_files; temp_index_i++)
            {
                /* Compare with the next entry in the directory list. */
                if(p_subdir_info[temp_index_i] > p_subdir_info[deepest_dir])
                {
                    deepest_dir = temp_index_i;
                }
            }

            /* step 3 - delete the dir which has more subdirs on every traversal */
            if (p_subdir_info[deepest_dir] != 0)
            {
                JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"JFFS_DeleteSubDirs()","Deleting %s @ %d, Depth : %d",
                        p_active_file_info[deepest_dir].name,
                        deepest_dir,
                        p_subdir_info[deepest_dir]));
                status = HDISHIM_FlashDeleteDirectory(p_active_file_info[deepest_dir].name);
                if(FFS_ERR_OK != (FFS_ERROR)status)
                {
                    ffs_err = ffs_ConvertHDItoAPIErr(status);
                    JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"JFFS_DeleteSubDirs()"," HDISHIM_FlashDeleteDirectory(%s) Failed with HDI 0x%X : FFS 0x%X",
                                p_active_file_info[deepest_dir].name,
                                status,
                                ffs_err));
                }

                /* Sub Directory is deleted! So update its depth to zero. */
                p_subdir_info[deepest_dir] = 0;
            }
            else
            {
                /* This means there is no more sub directories under the given directory. */
                JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "JFFS_DeleteSubDirs()","All Sub Directories Deleted!..."));
                break;
            }
        }
    }

    return ffs_err;
}
/****************************************************************************
 *  Function Name : jffs_CreateNewFile
 *  Description   : Writes a block of data to a file.Core base FFS always give the static value of File Size when
 *  application will call the APIFFS_GetFileSize but JFFS was returning the actual byte length in file,
 *  hence to keep the similarity b/w FFS and JFFS ,here when file is getting created CORE will seek to the End of the
 *  of the file and write the data to the END of file.
 *  Arguments In  : filename     Filename of the file to open
 *                               open_mode : indicates the open mode
 *                                           O_RDONLY ,
 *                                           O_WRONLY,
 *                                           O_RDWR
 *                              file_size       : Byte length of the file.  For new files
 *  Modifies      : file_id     Receives the file identifier for the file.*
 *
 *
 ******************************************************************************/

FFS_ERROR jffs_CreateNewFile( ULONG *file_id,const UBYTE *filename,int open_mode,ULONG file_size)
{
    HDI_STATUS status = OK;
    FFS_ERROR ffs_err = FFS_ERR_OK;
    /* CQ:1141576*/
    status = HDISHIM_FlashFileOpen(( UBYTE *) filename, open_mode,TRUE,file_id,S_IRWXU);

    if(status == OK)
    {
        /* check to ensure file_size is minimum 4 bytes */
        if(file_size < JFFS_MINIMUM_FILE_SIZE)
        {
            file_size = JFFS_MINIMUM_FILE_SIZE;
        }
        /*  Writting always 4 bytes "JFFS" at the END of File */
        status = HDISHIM_FlashFileWrite(*file_id,(file_size -JFFS_MINIMUM_FILE_SIZE),(const UBYTE *)"JFFS", JFFS_MINIMUM_FILE_SIZE,SEEK_SET);

        if(OK == status)
        {
            if(open_mode == (int)O_RDONLY)
            {
                 HDISHIM_FlashFileClose(*file_id);
                 *file_id = FFS_INVALID_FILE_ID;
                 status = (STATUS)HDISHIM_FlashFileOpen(( UBYTE *) filename, (int)open_mode,FALSE,file_id,S_IRWXU);
            }
        }

        if(status != OK)
        {
            if (FFS_INVALID_FILE_ID != *file_id)
            {
                HDISHIM_FlashFileClose(*file_id);
            }

            HDISHIM_FlashFileDelete( filename);
        }
    }

    if (status != OK)
    {
       ffs_err = ffs_ConvertHDItoAPIErr(status);
    }

    return ffs_err;
}



/****************************************************************************
 *  Function Name : ffs_ConvertHDItoAPIErr
 *  Description   : It will just convert the HDI Erros to FFS Error.
 *  Arguments In  : err : err value from HDI call.
 ******************************************************************************/

FFS_ERROR ffs_ConvertHDItoAPIErr(ULONG err)
{
    FFS_ERROR ffs_err;
    switch(err)
    {
        case OK:
          ffs_err = FFS_ERR_OK;
          break;
        case HDI_FFS_ERR_FILE_NOT_FOUND:
          ffs_err = FFS_ERR_FILE_NOT_FOUND;
          break;
        case HDI_FFS_ERR_OUT_OF_SPACE:
          ffs_err = FFS_ERR_OUT_OF_SPACE;
          break;
        case HDI_FFS_ERR_FILE_EXISTS:
          ffs_err = FFS_ERR_FILE_EXISTS;
          break;
        case HDI_FFS_ERR_PARAMETER:
          ffs_err = FFS_ERR_PARAMETER;
          break;
        case HDI_FFS_ERR_END_OF_FILE:
          ffs_err = FFS_ERR_END_OF_FILE;
          break;
        case HDI_FFS_ERR_DIR_CREATE_PATH_EXISTS:
          ffs_err = FFS_ERR_DIR_ALREADY_EXISTS ;
          break;
        case HDI_FFS_ERR_DIR_CREATE_NO_PERMISSION:
          ffs_err = FFS_ERR_ACCESS_DENIED;
          break;
        case HDI_FFS_ERR_DIR_CREATE_PATH_NOT_FOUND:
          ffs_err = FFS_ERR_DIR_PATH_NOT_FOUND;
          break;
        case HDI_FFS_ERR_DIR_CREATE_OUT_OF_SPACE:
          ffs_err = FFS_ERR_OUT_OF_SPACE;
          break;
        case HDI_FFS_ERR_DIR_DELETE_NOT_DIRECTORY:
          ffs_err = FFS_ERR_NOT_A_DIR;
          break;
        case HDI_FFS_ERR_DIR_DELETE_NO_PERMISSION:
          ffs_err = FFS_ERR_ACCESS_DENIED;
          break;
        case HDI_FFS_ERR_DIR_DELETE_PATH_NOT_FOUND:
          ffs_err = FFS_ERR_DIR_PATH_NOT_FOUND;
          break;
        case HDI_FFS_ERR_DIR_DELETE_DIR_BUSY:
          ffs_err = FFS_ERR_DIR_BUSY;
          break;
        case HDI_FFS_ERR_DIR_DELETE_NOT_EMPTY:
          ffs_err = FFS_ERR_DIR_IS_NOT_EMPTY;
          break;
        case HDI_FFS_ERR_DIR_CREATE_FAILED:
        case HDI_FFS_ERR_DIR_DELETE_FAILED:
        case HDI_FFS_ERR_FLASH_FAILED:
        default:
          ffs_err = FFS_ERR_FLASH_FAILED;
          break;
    }

    return ffs_err;
}

#endif /*JFFS_USED */


/******************************************
 * API
 ******************************************/

/****************************************************************************
 *  Function Name   : APIFFS_Open
 *  Description     : Opens an existing file or creates a new file.
 *  Arguments In    : filename    Filename of the file to open.
 *                    file_size   Byte length of the file.  For new files
 *                                this is used to specify the file length.
 *                                for existing files this field is ignored.
 *                    create      If TRUE, the file is created.  If a file
 *                                exists with the same name it is first deleted.
 *                                If FALSE, the file must already exist
 *                                otherwise the error FFS_ERR_FILE_NOT_FOUND is
 *                                generated.
 *                    open_mode : indicates the open mode
 *                    O_RDONLY ,
 *                    O_WRONLY,
 *                    O_RDWR
*                     open_flag : reserved for future use
 *  Modifies        : file_id     Receives the file identifier for the file.
 *  Returns         : FFS_ERR_OK
 *                    FFS_ERR_FILE_NOT_FOUND - Files does not exist.
 *                    FFS_ERR_OUT_OF_SPACE - There is no room in the FFS volume.
 *                    FFS_ERR_FLASH_FAILED - Flash device failed.
 *                    FFS_ERR_TIMEOUT - Semaphore timed out
 ******************************************************************************/
FFS_ERROR APIFFS_Open(const UBYTE *filename,OPEN_MODE open_mode, const ULONG file_size,
                          const BOOLEAN create,  ULONG *file_id, const ULONG open_flag)
{
    FFS_ERROR ffs_err = FFS_ERR_PARAMETER;

    if(filename != NULL)
    {
        ffs_err = COREFFS_Open(filename, open_mode, file_size, create, file_id, open_flag);
    }
    return ffs_err;
}

/****************************************************************************
 *  Function Name : APIFFS_Close
 *  Description   : Close the requested opened file
 *  Arguments In  : file_id     Receives the file identifier for the file.
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FILE_NOT_FOUND - Files does not exist.
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 ******************************************************************************/

FFS_ERROR APIFFS_Close(const ULONG file_id)
{
    return (COREFFS_Close(file_id));
}

/****************************************************************************
 *  Function Name : APIFFS_Write
 *  Description   : Writes a block of data to a file.
 *  Arguments In  : file_id      The file identifier.
 *                  offset       The byte offset into the file where the data
 *                               should be written to.
 *                  data         Pointer to the data.
 *                  length       The byte length of the data block.
 *                  write_flag : Reserved for future use.
 *  Modifies      :
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_END_OF_FILE - Attempted to write beyond end of file.
 *                  FFS_ERR_TIMEOUT - Semaphore timed out
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 ******************************************************************************/
FFS_ERROR APIFFS_Write(const ULONG file_id, const ULONG offset,
                           const UBYTE *data, const ULONG length,const ULONG write_flag)
{
    return (COREFFS_Write(file_id, offset, data, length, write_flag));
}

/****************************************************************************
 *  Function Name : APIFFS_Read
 *  Description   : Reads a block of data from a file.
 *  Arguments In  : file_id     The file identifier.
 *                  offset      The byte offset into the file where the data
 *                              should be read from.
 *                  data        Pointer to the data.
 *                  length      The byte length of the data block.
 *  Modifies      : length :    returns the actual data read.
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FILE_ERROR - Corrupt file.
 *                  FFS_ERR_TIMEOUT - Semaphore timed out
 ******************************************************************************/
FFS_ERROR APIFFS_Read(const ULONG file_id, const ULONG offset,
                           UBYTE *data,  ULONG * length)
{
    return (COREFFS_Read(file_id, offset, data, length));
}

/****************************************************************************
 *  Function Name : APIFFS_Delete
 *  Description   : Deletes a file.
 *  Arguments In  : filename    Name of the file.
 *  Modifies      :
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FILE_NOT_FOUND - Files does not exist.
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *                  FFS_ERR_TIMEOUT - Semaphore timed out
 *                  FFS_ERR_PARAMETER - Invalid Parameter
 ******************************************************************************/
FFS_ERROR APIFFS_Delete(const UBYTE *filename)
{
    FFS_ERROR ffs_err = FFS_ERR_PARAMETER;

    if(filename != NULL)
    {
        ffs_err = COREFFS_Delete(filename);
    }
    return ffs_err;
}

/****************************************************************************
 *  Function Name : APIFFS_GetFileInfo
 *  Description   : Gets information on a specific file.
 *                  Added for CQ83954
 *  Arguments In  : filename        Name of the file.
 *  Modifies      : file_id         Receives the file_id
 *                  file_size       Receives the file size
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_PARAMETER      - Invalid parameter specified.
 *                  FFS_ERR_FILE_NOT_FOUND - File does not exist.
 *
 ******************************************************************************/

FFS_ERROR APIFFS_GetFileInfo(const UBYTE *filename, ULONG *file_id,
                                 ULONG *file_size)
{
    FFS_ERROR ffs_err = FFS_ERR_PARAMETER;

    if(filename != NULL)
    {
        ffs_err = COREFFS_GetFileInfo(filename, file_id, file_size);
    }
    return ffs_err;
}

/****************************************************************************
 *  Function Name : APIFFS_GetFileSize
 *  Description   : Gets the file size from the provided file_id.
 *                  Added for CQ84053
 *  Arguments In  : file_id     File identifier.
 *  Modifies      : file_size   Receives the size of the file.
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_PARAMETER - Invalid parameter
 *                  FFS_ERR_FILE_NOT_FOUND - file_id is not found in FFS volume
 ******************************************************************************/

FFS_ERROR APIFFS_GetFileSize(const ULONG file_id, ULONG *file_size)
{
    return (COREFFS_GetFileSize(file_id, file_size));
}

/****************************************************************************
 *  Function Name : APIFFS_CreateDirectory
 *  Description   : Creates a new directory in the flash file system.
 *  Arguments In  : dir_name    Name of the directory to be created.
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_PARAMETER - If invalid parameter is passed.
 *                  FFS_ERR_DIR_ALREADY_EXISTS - if directory already exists for the requested path
 *                  FFS_ERR_ACCESS_DENIED - if there is no enough permission given to application to create the directory
 *                  FFS_ERR_DIR_PATH_NOT_FOUND - One of the directory / subdirectory in the given path name - is not found.
 *                  FFS_ERR_OUT_OF_SPACE - Not enough flash memory space to create directory for the given path
 *                  FFS_ERR_FLASH_FAILED - failure in flash programming / flash write / any other failures
 ******************************************************************************/

FFS_ERROR APIFFS_CreateDirectory(UBYTE *dir_name)
{
    return (COREFFS_CreateDirectory(dir_name));
}

/****************************************************************************
 *  Function Name : APIFFS_DeleteDirectory
 *  Description   : Deletes a directory in the flash file system.
 *  Arguments In  : dir_name : Name of the directory to be given.
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_PARAMETER - If invalid parameter is passed.
 *                  FFS_ERR_NOT_A_DIR - given pathname is not a directory
 *                  FFS_ERR_ACCESS_DENIED - if there is no enough permission given to application to create the directory
 *                  FFS_ERR_DIR_PATH_NOT_FOUND - One of the directory / subdirectory in the given path name - is not found.
 *                  FFS_ERR_DIR_IS_NOT_EMPTY - One or more files in the directory are not yet deleted
 *                  FFS_ERR_DIR_BUSY - Directory is in use by application or system
 *                  FFS_ERR_FLASH_FAILED - failure in flash programming / flash write / any other failures
 ******************************************************************************/

FFS_ERROR APIFFS_DeleteDirectory(UBYTE *dir_name)
{
    return(COREFFS_DeleteDirectory(dir_name));
}

/****************************************************************************
 *
 *  Function Name : APIFFS_GetAllActiveFileNames
 *  Description   : This is used to get all the no of active files and its file names that are
 *                       matching with given dir name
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

FFS_ERROR APIFFS_GetAllActiveFileNames( UBYTE *dir_name, FFS_ACTIVE_FILES_INFO *ffs_active_file_info)
{
    FFS_ERROR ffs_err = FFS_ERR_NOT_SUPPORTED;

    do
    {
        if((NULL == ffs_active_file_info) ||
            (0 == ffs_active_file_info->no_of_active_files) ||
            (NULL == ffs_active_file_info->p_active_file_names))
        {
            ffs_err = FFS_ERR_PARAMETER;
#ifdef CORE_JFFS_DBG
            JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIFFS_GetAllActiveFileNames","INVALID PARAMETER" ));
#elif defined FFS_DEBUG
            FFS_LOG(("APIFFS_GetAllActiveFileNames() : INVALID PARAMETER" ));
#endif
            break;
        }

        if ((NULL != dir_name) &&
            (('\0' == dir_name[0]) || ((strlen((const char *)dir_name) + 1) > FFS_MAX_FILENAME_LENGTH)))
        {
            ffs_err = FFS_ERR_PARAMETER;

#ifdef CORE_JFFS_DBG
            JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIFFS_GetAllActiveFileNames","INVALID PARAMETER :Empty Dir Name is passed" ));
#elif defined FFS_DEBUG
            FFS_LOG((" APIFFS_GetAllActiveFileNames : INVALID PARAMETER :Empty Dir Name is passed"));
#endif
            break;
        }

#if defined FFS_USED
        ffs_err = FFS_GetActiveFileInfo(dir_name, NULL, ffs_active_file_info);
        FFS_LOG((" APIFFS_GetAllActiveFileNames END status  : %d ",ffs_err));
#elif defined JFFS_USED
        ffs_err = JFFS_GetActiveFileNames(dir_name, ffs_active_file_info);
        JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIFFS_GetAllActiveFileNames","END status  : %d ",ffs_err));
#endif

    }while(0);

    return ffs_err;
}

/****************************************************************************
 *
 *  Function Name : APIFFS_GetNoOfActiveFileNames
 *  Description   : This is used to get the no of active files that are matching with given dir name
 *
 *  Arguments   : In  : dir_name - Name of the dir
 *                     If dir name is specified it will look for the given directory name.
 *                     If dir name is passed as NULL, it will look for the entire FFS volume
 *                       Out : no_of_active_files - update the no of active files that are matching
 *                                                            with the given dir name.
 *  Modifies      : no_of_active_files
 *
 *  Returns       : FFS_ERR_OK          Success
 *                      FFS_ERR_FILE     If Mem lock fails
 *
 ******************************************************************************/

FFS_ERROR APIFFS_GetNoOfActiveFileNames (UBYTE *dir_name, ULONG *p_no_of_active_files)
{
    FFS_ERROR ffs_err = FFS_ERR_NOT_SUPPORTED;

    do
    {
        if(NULL == p_no_of_active_files)
        {
            ffs_err = FFS_ERR_PARAMETER;

#ifdef CORE_JFFS_DBG
            JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "APIFFS_GetNoOfActiveFileNames","INVALID PARAMETER : p_no_of_active_files is NULL"));
#elif defined FFS_DEBUG
            FFS_LOG((" APIFFS_GetNoOfActiveFileNames : INVALID PARAMETER : p_no_of_active_files is NULL "));
#endif
            break;
        }

        if ((NULL != dir_name) &&
            (('\0' == dir_name[0]) || ((strlen((const char *)dir_name) + 1) > FFS_MAX_FILENAME_LENGTH)))
        {
            ffs_err = FFS_ERR_PARAMETER;
#ifdef CORE_JFFS_DBG
            JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIFFS_GetNoOfActiveFileNames","INVALID PARAMETER :Empty Dir Name is passed" ));
#elif defined FFS_DEBUG
            FFS_LOG((" APIFFS_GetNoOfActiveFileNames : INVALID PARAMETER :Empty Dir Name is passed"));
#endif
            break;
        }

#if defined FFS_USED
        FFS_LOG((" APIFFS_GetNoOfActiveFileNames :Calling FFS_GetActiveFileInfo for dir : %s ",dir_name));

        ffs_err = FFS_GetActiveFileInfo(dir_name, p_no_of_active_files, NULL);

        FFS_LOG((" APIFFS_GetNoOfActiveFileNames END status  : %d ",ffs_err));

#elif defined JFFS_USED
        JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIFFS_GetNoOfActiveFileNames","Calling JFFS_GetNoOfActiveFiles for dir : %s ",dir_name));

        ffs_err = JFFS_GetNoOfActiveFiles(dir_name, p_no_of_active_files);

        JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"APIFFS_GetNoOfActiveFileNames","END status  : %d *p_no_of_active_files : %d",ffs_err, *p_no_of_active_files ));
#endif

    }while(0);


    return ffs_err;



}

/****************************************************************************
 *  Function Name : COREFFS_Open
 *  Description   : Opens an existing file or creates a new file.
 *  Arguments In  : filename    Filename of the file to open.
 *                  file_size   Byte length of the file.  For new files
 *                              this is used to specify the file length.
 *                              for existing files this field is ignored.
 *                  create      If TRUE, the file is created.  If a file
 *                              exists with the same name it is first deleted.
 *                              If FALSE, the file must already exist
 *                              otherwise the error FFS_ERR_FILE_NOT_FOUND is
 *                              generated.
 *                  open_mode : indicates the open mode
 *                  O_RDONLY ,
 *                  O_WRONLY,
 *                  O_RDWR
 *                  open_flag : reserved for future use
 *  Modifies      : file_id     Receives the file identifier for the file.
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FILE_NOT_FOUND - Files does not exist.
 *                  FFS_ERR_OUT_OF_SPACE - There is no room in the FFS volume.
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *                  FFS_ERR_TIMEOUT - Semaphore timed out
 ******************************************************************************/
FFS_ERROR COREFFS_Open(const UBYTE *filename,OPEN_MODE open_mode, const ULONG file_size,
                          const BOOLEAN create,  ULONG *file_id, const ULONG open_flag)
{
    FFS_ERROR ffs_err;

#if defined FFS_USED
    {
        USHORT      ffs_file_id;
        ffs_err =  FFS_Open(filename,open_mode, file_size,create,&ffs_file_id,open_flag);
        *file_id = (ULONG)ffs_file_id;
    }
#elif defined JFFS_USED
    ffs_err =  JFFS_Open(filename,open_mode,file_size,create,file_id);/*Added for JFFS */
#else
    ffs_err =  FFS_ERR_NOT_SUPPORTED;
#endif

    return ffs_err;
}

/****************************************************************************
 *  Function Name : COREFFS_Close
 *  Description   : Close the requested opened file
 *  Arguments In  : file_id     Receives the file identifier for the file.
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FILE_NOT_FOUND - Files does not exist.
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 ******************************************************************************/

FFS_ERROR COREFFS_Close(const ULONG file_id)
{

#if defined FFS_USED
    return FFS_Close(file_id);
#elif defined JFFS_USED
    return JFFS_Close(file_id);/*Added for JFFS */
#else
    return FFS_ERR_NOT_SUPPORTED;
#endif

}

/****************************************************************************
 *  Function Name : COREFFS_Write
 *  Description   : Writes a block of data to a file.
 *  Arguments In  : file_id     The file identifier.
 *                  offset      The byte offset into the file where the data
 *                              should be written to.
 *                  data        Pointer to the data.
 *                  length      The byte length of the data block.
 *                  write_flag :Reserved for future use.
 *  Modifies      :
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_END_OF_FILE - Attempted to write beyond end of file.
 *                  FFS_ERR_TIMEOUT - Semaphore timed out
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 ******************************************************************************/
FFS_ERROR COREFFS_Write(const ULONG file_id, const ULONG offset,
                           const UBYTE *data, const ULONG length,const ULONG write_flag)
{

#if defined FFS_USED
    return FFS_Write((const USHORT)file_id, offset,data, length,write_flag);
#elif defined JFFS_USED
    return JFFS_Write(file_id,offset,data,length,write_flag);
#else
    return FFS_ERR_NOT_SUPPORTED;
#endif
}

/****************************************************************************
 *  Function Name : COREFFS_Read
 *  Description   : Reads a block of data from a file.
 *  Arguments In  : file_id     The file identifier.
 *                  offset      The byte offset into the file where the data
 *                              should be read from.
 *                  data        Pointer to the data.
 *                  length      The byte length of the data block.
 *  Modifies      : length      : returns the actual data read.
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FILE_ERROR - Corrupt file.
 *                  FFS_ERR_TIMEOUT - Semaphore timed out
 ******************************************************************************/
FFS_ERROR COREFFS_Read(const ULONG file_id, const ULONG offset,
                           UBYTE *data,  ULONG * length)
{

#if defined FFS_USED
    return FFS_Read((const USHORT)file_id, offset,data,  length);
#elif defined JFFS_USED
    return JFFS_Read(file_id,offset,data,length);
#else
    return FFS_ERR_NOT_SUPPORTED;
#endif

 }

/****************************************************************************
 *  Function Name : COREFFS_Delete
 *  Description   : Deletes a file.
 *  Arguments In  : filename    Name of the file.
 *  Modifies      :
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FILE_NOT_FOUND - Files does not exist.
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *                  FFS_ERR_TIMEOUT - Semaphore timed out
 *                  FFS_ERR_PARAMETER - Invalid Parameter
 ******************************************************************************/
FFS_ERROR COREFFS_Delete(const UBYTE *filename)
{

#if defined FFS_USED
    return FFS_Delete(filename);
#elif defined JFFS_USED
    return JFFS_Delete(filename);
#else
    return FFS_ERR_NOT_SUPPORTED;
#endif

}

/****************************************************************************
 *  Function Name : COREFFS_GetFileInfo
 *  Description   : Gets information on a specific file.
 *                  Added for CQ83954
 *  Arguments In  : filename        Name of the file.
 *  Modifies      : file_id         Receives the file_id
 *                          file_size       Receives the file size
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_PARAMETER      - Invalid parameter specified.
 *                  FFS_ERR_FILE_NOT_FOUND - File does not exist.
 *
 ******************************************************************************/

FFS_ERROR COREFFS_GetFileInfo(const UBYTE *filename, ULONG *file_id,
                                 ULONG *file_size)
{
    FFS_ERROR ffs_err;

#if defined FFS_USED
{
    USHORT      ffs_file_id;
     ffs_err = FFS_GetFileInfo(filename,&ffs_file_id,file_size);
     *file_id = (ULONG)ffs_file_id;
}
#elif defined JFFS_USED
    ffs_err = JFFS_GetFileInfo(filename, file_id,file_size);
#else
    ffs_err =  FFS_ERR_NOT_SUPPORTED;
#endif

    return ffs_err;
}

/****************************************************************************
 *  Function Name : COREFFS_GetFileSize
 *  Description   : Gets the file size from the provided file_id.
 *                  Added for CQ84053
 *  Arguments In  : file_id     File identifier.
 *  Modifies      : file_size   Receives the size of the file.
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_PARAMETER - Invalid parameter
 *                  FFS_ERR_FILE_NOT_FOUND - file_id is not found in FFS volume
 ******************************************************************************/

FFS_ERROR COREFFS_GetFileSize(const ULONG file_id, ULONG *file_size)
{

#if defined FFS_USED
    return FFS_GetFileSize((const USHORT)file_id, file_size);
#elif defined JFFS_USED
    return JFFS_GetFileSize(file_id, file_size);
#else
    return FFS_ERR_NOT_SUPPORTED;
#endif

}

/****************************************************************************
 *  Function Name : COREFFS_CreateDirectory
 *  Description   : Creates a new directory in the flash file system.
 *  Arguments In  : dir_name    Name of the directory to be created.
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_PARAMETER - If invalid parameter is passed.
 *                  FFS_ERR_DIR_ALREADY_EXISTS - if directory already exists for the requested path
 *                  FFS_ERR_ACCESS_DENIED - if there is no enough permission given to application to create the directory
 *                  FFS_ERR_DIR_PATH_NOT_FOUND - One of the directory / subdirectory in the given path name - is not found.
 *                  FFS_ERR_OUT_OF_SPACE - Not enough flash memory space to create directory for the given path
 *                  FFS_ERR_FLASH_FAILED - failure in flash programming / flash write / any other failures
 ******************************************************************************/

FFS_ERROR COREFFS_CreateDirectory(UBYTE *dir_name)
{

    /* CQ998871 */
    FFS_ERROR ffs_err = FFS_ERR_OK;

#ifdef JFFS_USED
    if((NULL != dir_name) && ('\0' != dir_name[0]))
    {
       ffs_err = JFFS_CreateDirectory(dir_name);
    }
    else
    {
        ffs_err = FFS_ERR_PARAMETER;
    }
#endif /* JFFS_USED */

    return ffs_err;

}

/****************************************************************************
 *  Function Name : COREFS_DeleteDirectory
 *  Description   : Deletes a directory in the flash file system.
 *  Arguments In  : dir_name : Name of the directory to be deleted.
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_PARAMETER - If invalid parameter is passed.
 *                  FFS_ERR_NOT_A_DIR - given pathname is not a directory
 *                  FFS_ERR_ACCESS_DENIED - if there is no enough permission given to application to create the directory
 *                  FFS_ERR_DIR_PATH_NOT_FOUND - One of the directory / subdirectory in the given path name - is not found.
 *                  FFS_ERR_DIR_IS_NOT_EMPTY - One or more files in the directory are not yet deleted
 *                  FFS_ERR_DIR_BUSY - Directory is in use by application or system
 *                  FFS_ERR_FLASH_FAILED - failure in flash programming / flash write / any other failures
 ******************************************************************************/

FFS_ERROR COREFFS_DeleteDirectory(UBYTE *dir_name)
{
    /* CQ998871 */
    FFS_ERROR ffs_err = FFS_ERR_OK;

    do
    {
        if((NULL == dir_name) || ('\0' == dir_name[0]) || ((strlen((const char *)dir_name) + 1) > FFS_MAX_FILENAME_LENGTH))
        {
#ifdef CORE_JFFS_DBG
            JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREFFS_DeleteDirectory()","INVALID DIR NAME" ));
#elif defined FFS_DEBUG
            FFS_LOG(("COREFFS_DeleteDirectory() : INVALID DIR NAME" ));
#endif
            ffs_err = FFS_ERR_PARAMETER;
            break;
        }

#if defined JFFS_USED

        ffs_err = JFFS_DeleteDirectory(dir_name);

#elif defined FFS_USED
        {
            UBYTE *truncated_dir_name = NULL;
            BOOLEAN isCoreMemory = FALSE;

            FFS_LOG(("COREFFS_DeleteDirectory(): dir_name %s is less than max file name length", dir_name));

            /* Please make sure you check for specified directory with a leading "/" and trailing "/"  */
            /* It is recommended engine passes this but it is mandatory for Core to handle it even if Engine doesn't pass it */
            if(dir_name[strlen((const char *)dir_name) - 1] == '/')
            {
                FFS_LOG(("COREFFS_DeleteDirectory(): dir_name %s ends with trailing slash", dir_name));
                truncated_dir_name = dir_name;
            }
            else
            {
                    FFS_LOG(("COREFFS_DeleteDirectory(): dir_name %s is not end with trailing slash, so add it", dir_name));
                    /* +1 is o insert '/' if it is not there */
                    truncated_dir_name = APIPseudoMalloc(strlen((const char *)dir_name) + 2);

                    if(NULL == truncated_dir_name)
                    {
                        FFS_LOG(("COREFFS_DeleteDirectory(): API MALLOC Failed"));
                        ffs_err = FFS_ERR_PARAMETER;
                        break;
                    }

                    memset(truncated_dir_name, 0x00, strlen((const char *)dir_name) + 2);
                    strncpy((char *)truncated_dir_name, (char *)dir_name, (strlen((const char *)dir_name) + 1));
                    strcat((char *)truncated_dir_name,(const char *)FFS_DIR_TERMINATED_SLASH);
                    isCoreMemory = TRUE;
            }

            FFS_LOG(("COREFFS_DeleteDirectory(): dir_name %s after truncation %s", dir_name,truncated_dir_name));
            ffs_err = FFS_DeleteDirectory(truncated_dir_name);
            if((TRUE == isCoreMemory) && (NULL != truncated_dir_name))
            {
                FFS_LOG(("FFS_DeleteDirectory : freeing CORE memory (dirname memory) "));
                /* free the memory here, since this is allocated by CORE in COREFFS_DeleteDirectory() */
                APIPseudoFree(truncated_dir_name);
            }
        }    
#endif
    }while(0);

#ifdef CORE_JFFS_DBG
    JFFS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREFFS_DeleteDirectory()","END : return value 0x%x ",ffs_err));
#elif defined FFS_DEBUG
    FFS_LOG(("COREFFS_DeleteDirectory : END : return value 0x%x ",ffs_err));
#endif

    return ffs_err;
}

/****************************************************************************
 *  Function Name      : ffs_UpdateFileData
 *  Description        : This function has been created to provide support  of  APIFFS_GetFileInfo in case of JFFS
 *  here for all open files core will store the corresponding file_id and Modes.This function information is
 *  always get updated whenever file is CLOSE,DELETE or OPEN
 *  Arguments In       : file_id   : File identifier.
 *                     : open_mode : indicates the open mode
 *                       O_RDONLY
 *                       O_WRONLY
 *                       O_RDWR
 *                     : filename Filename of opened file.
 *                     : pos : Index in Array where we have to store these data.
 *  Returns            : None
 ******************************************************************************/

void ffs_UpdateFileData(const UBYTE *filename, OPEN_MODE open_mode,ULONG file_id,USHORT pos)
{
    if(pos < FFS_MAX_OPEN_FILE)     /* To avoid Possible creation of out-of-bounds pointer */
    {
        DvbStrCpy((UBYTE*)file_data[pos].filename,(UBYTE*)filename);
        file_data[pos].file_id = file_id;
        file_data[pos].mode = open_mode;
    }
 }


/****************************************************************************
 *  Function Name   : ffs_serachByFileID
 *  Description     : It will search requested file_id among list of open files
 *  Arguments In    : file_id               : File identifier.
 *  Modifies        : position              : Index in Array where file data is present.
 *  Returns         : FFS_ERR_OK            : If File is open and it is present in list of open file.
 *                  : FFS_ERR_FILE_NOT_FOUND:If File is closed and not present among the list of open file
 ******************************************************************************/

FFS_ERROR  ffs_searchByFileID(const ULONG file_id,USHORT *position)
{
    USHORT pos = 0;
    FFS_ERROR ffs_err = FFS_ERR_FILE;

    while(pos < FFS_MAX_OPEN_FILE)
    {
        if((file_data[pos].file_id)==file_id)
        {
            *position = pos;
            ffs_err = FFS_ERR_OK;
            break;
        }
        pos++;
    }/*End While */
    if(pos == FFS_MAX_OPEN_FILE)
    {
        *position = FFS_INVALID_INDEX;
         ffs_err = FFS_ERR_FILE_NOT_FOUND;
    }
    return ffs_err;
}

/****************************************************************************
 *  Function Name : ffs_IsFileOpen
 *  Description   : It will check weather file is allready opened or not
 *  Arguments In  : open_mode : indicates the open mode
 *                  O_RDONLY
 *                  O_WRONLY
 *                  O_RDWR
 *                : filename Filename of opened file.
 *  Modifies      : position                : Index in  Array where we have stored data for requested file.
 *  Returns       : FFS_ERR_OK              : If file found
 *                : FFS_ERR_FILE_NOT_FOUND  :If File not Opened
 ******************************************************************************/
FFS_ERROR ffs_IsFileOpen(const UBYTE *filename,BOOLEAN *Is_Opened,USHORT *position)
{

  BOOLEAN Is_Same = FALSE ;
  USHORT pos = 0 ;
  FFS_ERROR ffs_err = FFS_ERR_FILE;

    while(pos < FFS_MAX_OPEN_FILE)
     {
             DvbStrCmp((UBYTE*)file_data[pos].filename,(UBYTE*)filename,&Is_Same);
             if((Is_Same == TRUE)&&(file_data[pos].file_id != FFS_INVALID_FILE_ID))
             {
                 *Is_Opened = TRUE;
                 *position = pos;
                  ffs_err = FFS_ERR_OK;
                  break ;
             }
        pos++;
    }
   if(pos == (USHORT)FFS_MAX_OPEN_FILE)
    {
        *Is_Opened = FALSE;
        *position = FFS_INVALID_INDEX;
         ffs_err = FFS_ERR_FILE_NOT_FOUND;
    }

return ffs_err;
}

/****************************************************************************
 *  Function Name       : ffs_GetEmptySlot
 *  Description         : At the max only 20 files can be opened.This function find the position in Array where
 *                        to store the file info
 *  Modifies            : position : Index in  Array where we have store file info
 *  Returns             : FFS_ERR_OK  :If able to get the empty slot
 *                      : FFS_ERR_MAX_OPEN_FILES_REACHED :If Max(20) no.file are allready Opened.
 ******************************************************************************/
FFS_ERROR ffs_GetEmptySlot(USHORT *position)
{
    FFS_ERROR ffs_err;
    USHORT pos = 0;

    while((pos < FFS_MAX_OPEN_FILE) && (file_data[pos].file_id != FFS_INVALID_FILE_ID))
    {
        pos = pos + 1;
    }
    if(pos == (USHORT)FFS_MAX_OPEN_FILE)
    {
        ffs_err = FFS_ERR_MAX_OPEN_FILES_REACHED;
    }
    else
    {
        ffs_err = FFS_ERR_OK;
        *position = pos;
    }
    return ffs_err;
}

/****************************************************************************
 *  Function Name       : ffs_DataInitialise
 *  Description         : It will Reset data
 ******************************************************************************/
void ffs_DataInitialise()
{
    USHORT indx;

    for(indx = 0;indx <FFS_MAX_OPEN_FILE;indx++)
    {
        file_data[indx].file_id = FFS_INVALID_FILE_ID;
        file_data[indx].mode = O_NONE;
        file_data[indx].filename[0] ='\0';
    }

}

/****************************************************************************
 *  Function Name : ffs_IsActionAllowed
 *  Description   : It will check weather READ/WRITE operation are allowed on file
 *  Arguments In  : open_mode : indicates the open mode
 *                  O_RDONLY
 *                  O_WRONLY
 *                  O_RDWR
 *                : file_id : File Identifier
 *  Modifies      : None
 *  Returns       : FFS_ERR_OK  :Action allowed
 *                : FFS_ERR_FILE_NOT_FOUND :File not Opened
 *                : FFS_ERR_OPEN_MODE :Read/Write performed in wrong open mode.
 ******************************************************************************/
FFS_ERROR ffs_IsActionAllowed( const ULONG file_id,FFS_OP operation)
{
    USHORT pos = 0 ;
    FFS_ERROR ffs_err = FFS_ERR_FILE;
    BOOLEAN Is_Opened = FALSE;

    while(pos < FFS_MAX_OPEN_FILE)
    {
        if(file_data[pos].file_id == file_id)
        {
           Is_Opened = TRUE;

           if((file_data[pos].mode == O_RDONLY)&&(operation == FFS_OPREAD))
           {
              ffs_err  = FFS_ERR_OK;
              break;
           }
           else if((file_data[pos].mode == O_WRONLY)&&(operation == FFS_OPWRITE))
           {
              ffs_err  = FFS_ERR_OK;
              break;
           }
           else if(file_data[pos].mode == O_RDWR)
           {
               ffs_err = FFS_ERR_OK;
               break ;
           }
        }
        pos++;
    }/*End While*/

    if(pos == FFS_MAX_OPEN_FILE)
    {
        if(Is_Opened == TRUE)
        {
            ffs_err = FFS_ERR_OPEN_MODE;
        }
        else
        {
                ffs_err = FFS_ERR_FILE_NOT_FOUND;
        }
    }
    return ffs_err;
}

