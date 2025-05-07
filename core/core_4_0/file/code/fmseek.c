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
*  File Name           :    FMSeek.c
*  Author              :    A.Boden
*  Originated          :
*
*  Description         :    File seek function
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

#include "type.h"
#include "apitype.h"
#include "cmi_cmm.h"
#include "file_int.h"


/*******************************************************************************
 *
 *  Function Name : FMSeek
 *  Description   : File location move function
 *
 *  Parameters    : file_handle     a referance to the file
 *                  offset          the amount to move
 *                  origin          the way to move in the file
 *  Changes       : 
 *  Returns       : STATUS
 *    
 ******************************************************************************/
STATUS FMSeek (FM_FILE *file_handle, LONG *offset, int origin)
{
    STATUS  status;
    HANDLE_ENTRY   *handle = NULL;
    LONG temp_offset = 0;
    
    /* lock handle entry for use */
    status = HandleLock (file_handle, &handle);

    if (status == OK)
    {
        /* Set position in file relative to passed data */
        switch (origin)
        {
            case FM_SEEK_CUR:
                temp_offset = handle->file_position + *offset;
                if ((temp_offset >= 0) && ((ULONG)temp_offset <= handle->file_length))
                {
                    handle->file_position += (ULONG)*offset;
                }
                else
                {
                    status = ERR_FILE_EOF;
                }
                break;

            case FM_SEEK_END:
                /* invert sign of offset if negitive */
                if (*offset < 0)
                    *offset = (0 - *offset);

                temp_offset = handle->file_length - *offset;
                if (temp_offset >= 0)
                {
                    handle->file_position = temp_offset;
                }
                else
                {
                    status = ERR_FILE_EOF;
                }

                break;

            default:
            case FM_SEEK_SET:
                /* invert sign of offset if negitive */
                if (*offset < 0)
                    *offset = (0 - *offset);

                handle->file_position = (ULONG)*offset;
                break;
        }

        /* check for eof or file seek error */
        if (handle->file_position >= handle->file_length)
        {
            handle->file_position = handle->file_length;
            status = ERR_FILE_EOF;
        }

        /* unlock the file handle and update status if OK */
        if (status == OK)
        {
            *offset = handle->file_position;
            status = HandleUnlock (file_handle);
        }
        else
            HandleUnlock (file_handle);
    }

    return (status);
}

