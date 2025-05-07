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
*  File Name           :    FMHandle.c
*  Author              :    A.Boden
*  Originated          :
*
*  Description         :    File handle handling routeens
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

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"

/* API includes */
#include "apitype.h"

/* Intermodule includes */
#include "cmi_cmm.h"

/* Intramodule includes */
#include "file_int.h"

/*******************************************************************************
 *
 *  Function Name : FindFreeFileHandle
 *  Description   : find a free file handle or create a file handle
 *
 *  Parameters    : file_handle     The resulting file handle
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS FindFreeFileHandle (FM_FILE *file_handle)
{
    STATUS      status = OK;
    FM_HANDLE   *handle;
    MEMORY_TAG  next_handle_tag;
    MEMORY_TAG  handle_tag;
    BOOLEAN     exit;
    UBYTE       count;

    /* set up the start of the linked handle list */
    handle_tag = g_file_data.handles_start;

    /* loop through the file handle blocks */
    do
    {
        /* reset variables */
        exit = FALSE;

        /* lock the handle block se we can scan it */
        status = CMIMemoryLock (handle_tag, (void**)&handle);

        if (status == OK)
        {
            /* get the default next handle tag */
            next_handle_tag = handle->handle_header.ram_tag;

            /* loop through the directory entries */
            for (count = 0; count < NO_HANDELS_PER_BLOCK; count++)
            {
                /* if the handle is not in use */
                if (handle->handle_entry[count].file_tag == NULL)
                {
                    /* update file handle to point to entry in handle table */
                    file_handle->ram_tag = handle_tag;
                    file_handle->handle_no = count;

                    /* exit do while and for loops */
                    exit = TRUE;
                    break;
                }
            }

            /* if at the end of the search but no free entries found */
            if (exit == FALSE && next_handle_tag == NULL)
            {
                /* build the new directory structure or exit with an error */
                status = CreateHandleBlock (&handle->handle_header.ram_tag);
                next_handle_tag = handle->handle_header.ram_tag;
            }

            /* return the directory struct to the mem manager */
            status = CMIMemoryUnlock (handle_tag);

            /* look at the next handle Block ether new or linked */
            if (status == OK && exit == FALSE)
                handle_tag = next_handle_tag;
        }

    } while (exit == FALSE && status == OK);


    return (status);
}

/*******************************************************************************
 *
 *  Function Name : ReleaseFileHandle
 *  Description   : release the referanced file handle and close down
 *                  handle list.
 *
 *  Parameters    : file_handle     The file handle to be released
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ReleseFileHandle (FM_FILE *file_handle)
{
    STATUS status = OK;
    FM_HANDLE *handle;
    int count;

    /* lock the handle block se we can scan it */
    status = CMIMemoryLock (file_handle->ram_tag, (void**)&handle);

    if (status == OK)
    {
        /* set the handle to not in use */
        handle->handle_entry[file_handle->handle_no].file_tag = NULL;

        /* look to see if block has any valid entries */
        for (count = 0; count < NO_HANDELS_PER_BLOCK; count++)
        {
            if (handle->handle_entry[count].file_tag != NULL)
                break;
        }

        /* return the directory to the mem manager */
        status = CMIMemoryUnlock (file_handle->ram_tag);

        /* look at the next directory */
        if (status == OK)
        {
            /* if at the end of the search but no free entries found */
            if (count == NO_HANDELS_PER_BLOCK)
            {
                /* build the new directory structure or exit with an error */
                status = ReleaseHandleBlock (&file_handle->ram_tag);
            }

            /* Clear the File handle */
            file_handle->ram_tag = NULL;
        }
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : CreateHandleBlock
 *  Description   : create a handle block in the handle list
 *
 *  Parameters    : next_handle_tag     The handle tag generated
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CreateHandleBlock (MEMORY_TAG *next_handle_tag)
{
    STATUS      status;
    FM_HANDLE   *phandle;
    MEMORY_TAG  new_handle_tag;

    /* alocate the new directory block */
    status = CMIMemoryRequest (&new_handle_tag, 0, sizeof (FM_HANDLE));

    /* if we got the memory */
    if (status == OK)
    {
        /* get the memorys address */
        status = CMIMemoryLock (new_handle_tag, (void**)&phandle);

        if (status == OK)
        {
            /* clear the memory down */
            memset (phandle, 0, sizeof (FM_HANDLE));

            /* update linked list */
            phandle->handle_header.ram_tag = *next_handle_tag;
            *next_handle_tag = new_handle_tag;

            /* return the memory to the mem manager */
            status = CMIMemoryUnlock (new_handle_tag);

        }
    }
    else
    {
      status = ERR_FILE_NO_MEMORY;
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : ReleaseHandleBlock
 *  Description   : release a handle block in the list
 *
 *  Parameters    : handle_tag      The handle tag to be removed
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ReleaseHandleBlock (MEMORY_TAG *handle_tag)
{
    BOOLEAN exit = FALSE;
    STATUS      status = OK;
    MEMORY_TAG  next_handle_tag;
    MEMORY_TAG  new_handle_tag;
    MEMORY_TAG  temp_handle_tag = NULL;
    FM_HANDLE   *phandle;

    /* dont release the first handle block */
    if (*handle_tag != g_file_data.handles_start)
    {
        /* get the memorys location */
        status = CMIMemoryLock (*handle_tag, (void**)&phandle);

        /* if we got the memory */
        if (status == OK)
        {
            /* get the next linked block */
            next_handle_tag = phandle->handle_header.ram_tag;

            /* re lock the memory */
            status = CMIMemoryUnlock (*handle_tag);

            if (status == OK)
            {
                /* Start at the begining */
                new_handle_tag = g_file_data.handles_start;

                do
                {
                    /* get the memorys location */
                    status = CMIMemoryLock (new_handle_tag, (void**)&phandle);

                    if (status == OK)
                    {
                        /* if this header block is pointing to the one to remove */
                        if (phandle->handle_header.ram_tag == *handle_tag)
                        {
                            /* update the link and exit loop */
                            phandle->handle_header.ram_tag = next_handle_tag;
                            exit = TRUE;
                        }
                        else if (phandle->handle_header.ram_tag == NULL)
                        {
                            /* not found in list */
                            exit = TRUE;
                            status = ERR_FILE_INVALID_REQ;
                        }
                        else
                            /* find the next block */
                            temp_handle_tag = phandle->handle_header.ram_tag;

                        /*Move to the next block if everything OK*/
                        if(status == OK)
                        {
                          /* unlock the memory */
                          status = CMIMemoryUnlock (new_handle_tag);
                          new_handle_tag= temp_handle_tag;
                        }
                        else /*close the block before leaving*/
                        {
                           CMIMemoryUnlock (new_handle_tag);
                        }
                    }

                } while (exit != TRUE && status == OK);

                if (status == OK)
                {
                    /* free block now all is ok */
                    status = CMIMemoryRelease (handle_tag);
                }
            }
        }
    }

    return (status);
}


/*******************************************************************************
 *
 *  Function Name : HandleLock
 *  Description   : Get a handle referance for use
 *
 *  Parameters    : Handle              The handle referance
 *                  file_handle_entry   The Handle once locked
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS HandleLock (FM_FILE *handle, HANDLE_ENTRY **file_handle_entry)
{
    STATUS      status = NOT_OK;
    FM_HANDLE   *file_handle;

    /* get the location of the handle */
    status = CMIMemoryLock (handle->ram_tag, (void**)&file_handle);

    if (status == OK)
    {
        /* Generate a pointer to the referance */
        *file_handle_entry = &file_handle->handle_entry[handle->handle_no];
        if ((*file_handle_entry)->file_tag == NULL)
        {
            status = ERR_FILE_HANDLE_INVALID;
        }
        else if ((*file_handle_entry)->file_tag == REMOVED_FILE_ENTRY)
        {
            status = ERR_FILE_HANDLE_INVALID;

             /* release the handle */
            (*file_handle_entry)->file_tag = NULL;
        }
    }
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : HandleUnlock
 *  Description   : Unlock a previously locked handle
 *
 *  Parameters    : Handle      The Handle locked
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS HandleUnlock (FM_FILE *handle)
{
    STATUS status;

    /* unlock the memory */
    status = CMIMemoryUnlock (handle->ram_tag);

    return (status);
}

