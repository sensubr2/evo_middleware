/*****************************************************************************
*  Copyright (c) 1997  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    File Manager
*  Task/Module Name    :    FILE
*  File Name           :    FMOpen.c
*  Author              :    A.Boden
*  Originated          :
*
*  Description         :    File open functions
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*
******************************************************************************/

#include <string.h>
#include "type.h"
#include "apitype.h"
#include "ucos.h"
#include "cmi_cmm.h"
#include "file_int.h"

/*******************************************************************************
 *
 *  Function Name : FMOpen
 *  Description   : file access set function
 *
 *  Parameters    : file_name           the file name and path to open
 *                  file_open_mode      the way to open the file
 *                  File_size           the size of the file
 *                  file_handle         a referance to the file
 *  Changes       :
 *  Returns       : STATUS
 *    
 ******************************************************************************/
STATUS FMOpen (const UBYTE *file_name, const UBYTE *file_open_mode, ULONG *File_size, FM_FILE *file_handle, UBYTE **p_p_obj_data)
{
    STATUS status;
    UBYTE  file_flags;
    UBYTE  dir_entry_no;
    MEMORY_TAG      dir_tag;
    FM_DIRECTORY    *pdir;
    HANDLE_ENTRY    *handle = NULL;
  /*	int i=0;  */	/* debug only */

    /* validate and indicae if file open for writing */
    status = BuildFileFlags (file_open_mode, &file_flags);

    if (status == OK)
    {
        /* search for file by name */
        status = FindFile (file_name, &file_flags, &dir_tag, &dir_entry_no);

        if (status == OK)
        {
            /* lock the directory for modification */
            status = CMIMemoryLock (dir_tag, (void**)&pdir);

            if (status == OK)
            {
                /* find free file handle */
                status = FindFreeFileHandle (file_handle);

                if (status == OK)
                {
                    /* if the file can be opened correctly */
                    status = validateFileOpen (&file_flags, &pdir->dir_entry[dir_entry_no]);

                    if (status == OK)
                    {
                        /* File to be created*/
                        if (file_flags & CREATE)
                        {
                            /* if open and create not for the first time */
                            if (pdir->dir_entry[dir_entry_no].ram_tag != NULL)
                            {
                                /* if file open already return error */
                                if (pdir->dir_entry[dir_entry_no].no_of_opens != 0)
                                    status = ERR_FILE_FILE_IN_USE;
                                else
                                {
                                    /* if not a flash file release the momory for the original file */
                                    if (!(pdir->dir_entry[dir_entry_no].flags & FLASH_FILE))
                                    {
                                        status = CMIMemoryRelease (&(pdir->dir_entry[dir_entry_no].ram_tag));
                                        pdir->dir_entry[dir_entry_no].ram_tag = NULL;
                                    }
                                }
                            }

                            if (status == OK)
                            {
                                /* get momory block if length valid (Flash FIles pass 0 size) */
                                if (*File_size != 0)
                                {
                                    status = CMIMemoryRequest (&pdir->dir_entry[dir_entry_no].ram_tag, 0, *File_size);
                                    if(status == OK)
                                    {
                                         status = CMIMemoryLock(pdir->dir_entry[dir_entry_no].ram_tag, (void**)p_p_obj_data);
                                    }
                                    else
                                    {
                                    status = ERR_FILE_NO_MEMORY;
                                    }

                                    pdir->dir_entry[dir_entry_no].file_length = *File_size;
                                }
        
                                /* update directory entry */
                                pdir->dir_entry[dir_entry_no].task_id = (ULONG)OSGetTaskID();
                                pdir->dir_entry[dir_entry_no].flags  |= file_flags;
                            }
                        }
                        else /*File not to be created - already exists*/
                        {
                          /*If flash file*/
                           if (pdir->dir_entry[dir_entry_no].flags & FLASH_FILE)
                           {
                             *p_p_obj_data = pdir->dir_entry[dir_entry_no].ram_tag;
                           }
                            else
                            {
                                status = CMIMemoryLock(pdir->dir_entry[dir_entry_no].ram_tag,
                                                   (void**)p_p_obj_data);
                            }
                        }


                        /* now update the file handle if file created or not */
                        if (status == OK)
                        {
                            /* lock the file handle entry */
                            status = HandleLock (file_handle, &handle);

                            /* an invalid handle is a handle not initialised this is ok hear */
                            if (status == OK || status == ERR_FILE_HANDLE_INVALID)
                            {
                                /* reset the status for further processing */
                                status = OK;

                                /* update directory entry */
                                pdir->dir_entry[dir_entry_no].no_of_opens++;

                                /* generate file handle from dir data */
                                handle->file_position = 0L;
                                handle->flags         = pdir->dir_entry[dir_entry_no].flags;
                                handle->file_length   = pdir->dir_entry[dir_entry_no].file_length;
                                handle->file_tag      = pdir->dir_entry[dir_entry_no].ram_tag;
                                handle->dir_tag       = dir_tag;
                                handle->dir_entry_no  = dir_entry_no;
                                *File_size            = handle->file_length;

                                /* unlock the file handle */
                                status = HandleUnlock (file_handle);
                            }
                        }
                    }
                }

                /* return the directory to the memory manager */
                if (status == OK)
                    status = CMIMemoryUnlock (dir_tag);
                else
                    CMIMemoryUnlock (dir_tag);
            }
        }
    }
/*	if (status != OK)  */	/* debug only */
/*	{
		i=1;
	}
*/

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : FMGetFileSize
 *  Description   : Gets the file size
 *
 *  Parameters    : file_name      the file name and path to open
 *                  file_size      pointer to file_size
 *  Changes       :
 *  Returns       : STATUS
 *    
 ******************************************************************************/
STATUS FMGetFileSize(const UBYTE *file_name, ULONG *file_size)
{
    STATUS status = ERR_FILE_NOT_FOUND;
    UBYTE  file_flags = 0;
    UBYTE  dir_entry_no = 0;
    MEMORY_TAG dir_tag = NULL;
    FM_DIRECTORY    *pdir = NULL;

    status = BuildFileFlags ((UBYTE *)"r", &file_flags);
    if (OK == status)
    {
        status = FindFile (file_name, &file_flags, &dir_tag, &dir_entry_no);

        if (OK == status)
        {
            status = CMIMemoryLock (dir_tag, (void**)&pdir);
            if (OK == status)
            {
                *file_size = pdir->dir_entry[dir_entry_no].file_length;
                status = CMIMemoryUnlock (dir_tag);
            }
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ValidateFileOpen
 *  Description   : Check if the file can be opened in the mode required
 *
 *  Parameters    : file_flags      The flags of the open
 *                  dir_entry       The location in the directory structure
 *  Changes       :
 *  Returns       : STATUS
 *    
 ******************************************************************************/
STATUS validateFileOpen (UBYTE *file_flags, FM_DIR_ENTRY *dir_entry)
{
    STATUS status = OK;

    /* if dir entry is open exec */
    if (dir_entry->flags  & OPEN_EXC)
    {
        status = ERR_FILE_FILE_IN_USE;
    }
    else if (*file_flags & OPEN_EXC)
    {
        /* set file to open exec if no else has it open */
        if (dir_entry->no_of_opens == 0)
            dir_entry->flags  |= OPEN_EXC;
        else
            status = ERR_FILE_FILE_IN_USE;
    }

    /* do not allow write to a flash file */
    if ((*file_flags & WRITE) && (dir_entry->flags & FLASH_FILE))
        status = ERR_FILE_NO_WRITE_TO_FLASH;

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : BuildFileFlags
 *  Description   : build the file flags from the open mode string
 *
 *  Parameters    : file_open_mode      The way to open the file
 *                  file_flags          The resulting flags
 *  Changes       :
 *  Returns       : STATUS
 *    
 ******************************************************************************/
STATUS BuildFileFlags (const UBYTE *file_open_mode, UBYTE *file_flags)
{
    STATUS status = OK;
    int len;

    /* find the length of the string */
    len = (int)strlen ((char*)file_open_mode);

    /* init file flags */
    *file_flags = 0;

    /* if 'r' or 'r+' set flags */
    if (file_open_mode[0] == 'r')
    {
        /* set read by default */
        *file_flags = (*file_flags | READ);

        if (len > 1)
        {
            /* set write if required */
            if (file_open_mode[1] == '+')
                *file_flags = (*file_flags | WRITE);
            else
                status = ERR_FILE_PARAMETER;
        }
    }
    else if (file_open_mode[0] == 'w')
    {
        /* set write and create as default */
        *file_flags = (*file_flags | CREATE);
        *file_flags = (*file_flags | WRITE);

        if (len > 1)
        {
            /* set read if rquired */
            if (file_open_mode[1] == '+')
                *file_flags = (*file_flags | READ);
            else
                status = ERR_FILE_PARAMETER;
        }
    }
    else
        status = ERR_FILE_PARAMETER;

    return (status);
}

