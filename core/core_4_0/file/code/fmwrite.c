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
*  File Name           :    FMWrite.c
*  Author              :    A.Boden
*  Originated          :
*
*  Description         :    File write functions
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
#include "cmi_cmm.h"
#include "file_int.h"

/*******************************************************************************
 *
 *  Function Name : FMWrite
 *  Description   : copy data to a file in ram
 *
 *  Parameters    : buffer          The data to be writen
 *                  size            The size of the data to write to the ram
 *                  file_handle     A referance to the file in ram
 *                  length          The length of the data writen to the file
 *  Changes       : 
 *  Returns       : STATUS
 *    
 ******************************************************************************/
STATUS FMWrite (const void *buffer, ULONG size, FM_FILE *file_handle, ULONG *length)
{
    BOOLEAN eof_found = FALSE;
    HANDLE_ENTRY    *handle = NULL;
    STATUS  status = OK;
    UBYTE   *file_offset;
    UBYTE   *file_origin;
    ULONG   len;

    /* lock handle entry fo use */
    status = HandleLock (file_handle, &handle);

    /* check for a valid file handle */
    if (status == OK)
    {
        /* check if file opend for writing */
        if (handle->flags & WRITE)
        {
            /* lock the memory before calculating the absolute memory location */
            status = CMIMemoryLock (handle->file_tag, (void**)&file_origin);

            if (status == OK)
            {
                /* The ram offset is the start of file + the current file position */
                file_offset = (file_origin + handle->file_position);

                /* The length of the read is the size */
                *length = size;

                /* if the read is beyond the end of file ristrict length to stop copying crap */
                len = (handle->file_length - handle->file_position);

                /* check for read passed eof */
                if (*length > len)
                {
                    *length = len;
                    eof_found = TRUE;
                }

                /* do the write */
                if (buffer != NULL)
                    memcpy (file_offset, buffer, *length);

                /* return the memory to the correct state */
                status = CMIMemoryUnlock (handle->file_tag);

                /* update the position pointer */
                if (status == OK)
                {
                    handle->file_position += *length;

                    /* set eof flag if required */
                    if (eof_found == TRUE)
                        status = ERR_FILE_EOF;
                }
                else
                    *length = 0;
            }
        }
        else
            status = ERR_FILE_INVALID_REQ;

        /* unlock the file handle and update status if OK */
        if (status == OK)
            status = HandleUnlock (file_handle);
        else
            HandleUnlock (file_handle);
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : FileFlashWrite
 *  Description   : secial function to setup a file referance toa file in flash
 *
 *  Parameters    : buffer          the data location in ram
 *                  size            the size of the file
 *                  file_handle     A referance to the file i ram
 *  Changes       :
 *  Returns       : STATUS
 *    
 ******************************************************************************/
STATUS FileFlashWrite(void *buffer, ULONG size, FM_FILE *file_handle)
{
    STATUS status;
    FM_DIRECTORY    *pdir;
    HANDLE_ENTRY    *handle = NULL;

    /* lock file handel entry for use */
    status = HandleLock (file_handle, &handle);

    /* Verify that the file handle exists */
    if (status == OK || status == ERR_FILE_HANDLE_INVALID)
    {
        /* check if file opend for writing */
        if (handle->flags & WRITE)
        {
            /* lock the memory block so we can play with the directory entry */
            status = CMIMemoryLock (handle->dir_tag, (void**)&pdir);

            /* an invalid handle is a handle not initialised this is ok hear */
            if (status == OK)
            {
                /* indicate that entry is a flash file  */
                pdir->dir_entry[handle->dir_entry_no].flags |= FLASH_FILE;

                /* point to the start of the file */
                pdir->dir_entry[handle->dir_entry_no].ram_tag = buffer;
                handle->file_tag = buffer;

                /* update file size */
                pdir->dir_entry[handle->dir_entry_no].file_length = size;
                handle->file_length = size;

                /* return the memory block to mem manager */
                status = CMIMemoryUnlock (handle->dir_tag);
            }
        }
        else
            status = ERR_FILE_INVALID_REQ;

        /* unlock the file handle and update status if OK */
        if (status == OK)
            status = HandleUnlock (file_handle);
        else
            HandleUnlock (file_handle);
    }

    return (status);
}


