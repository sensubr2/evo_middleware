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
*  File Name           :    FMRead.c
*  Author              :    A.Boden
*  Originated          :
*
*  Description         :    get data from the ram 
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
 *  Function Name : FMRead
 *  Description   : transfer data from ram to the aplication
 *
 *  Parameters    : buffer          where to put the data
 *                  size            The amount of data required
 *                  file_handle     A referance to the file
 *                  length          The amount of data moved
 *  Changes       : 
 *  Returns       : STATUS
 *    
 ******************************************************************************/
STATUS FMRead (void *buffer, ULONG size, FM_FILE *file_handle, ULONG *length)
{
    BOOLEAN eof_found = FALSE;
    HANDLE_ENTRY *handle = NULL;
    STATUS  status = OK;
    UBYTE   *file_offset;
    UBYTE   *file_origin;
    ULONG   len;

    /* lock the file handl entry */
    status = HandleLock (file_handle, &handle);

    if (status == OK)
    {
        /* only lock the memory if not in flash */
        if (!(handle->flags & FLASH_FILE))
            /* lock the memory before calculating the absolute memory location */
            status = CMIMemoryLock (handle->file_tag, (void**)&file_origin);
        else
            file_origin = (UBYTE*)handle->file_tag;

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

            /* do the read */
            if (buffer != NULL)
                memcpy (buffer, file_offset, *length);

            /* only return the memory if not in flash */
            if (!(handle->flags & FLASH_FILE))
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

        /* unlock the file handle and update status if OK */
        if (status == OK)
            status = HandleUnlock (file_handle);
        else
            HandleUnlock (file_handle);
    }

    return (status);
}

