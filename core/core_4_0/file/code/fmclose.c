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
*  File Name           :    FMClose.c
*  Author              :    A.Boden
*  Originated          :
*
*  Description         :    file close 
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

/* General includes */
#include "type.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "cmi_cmm.h"
#include "coredbg.h"

/* Intramodule includes */
#include "file_int.h"

/*******************************************************************************
 *
 *  Function Name : FMClose
 *  Description   : file close
 *
 *  Parameters    : file_handle     a pointer to the file control handle struct
 *  Changes       : None
 *  Returns       : STATUS          from subs
 *    
 ******************************************************************************/
STATUS FMClose (FM_FILE *file_handle)
{
    STATUS status;
    FM_DIRECTORY    *pDir;
    HANDLE_ENTRY    *handle = NULL;

    /* lock handle */
    status = HandleLock (file_handle, &handle);

    /* Verify that the file handle exists */
    if (status == OK)
    {
        /* lock the memory block so we can play with the directory entry */
        status = CMIMemoryLock (handle->dir_tag, (void**)&pDir);

        if (status == OK)
        {
            /*If not a Flash file*/
            if (!(pDir->dir_entry[handle->dir_entry_no].flags & FLASH_FILE))
            {   
                /*Unlock the file's memory*/
                status = CMIMemoryUnlock(pDir->dir_entry[handle->dir_entry_no].ram_tag);
            }
        
            if (pDir->dir_entry[handle->dir_entry_no].no_of_opens >= 1)
            {
                /* decriment the number of opens */
                pDir->dir_entry[handle->dir_entry_no].no_of_opens--;
            }
            else
            {
                /* if more closes than opens then tidy up */
                pDir->dir_entry[handle->dir_entry_no].no_of_opens = 0;

                CORE_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "FMClose", "Error: This is never expected"));
            }

            /* clear the Write flag */
            if (handle ->flags & WRITE)
                pDir->dir_entry[handle->dir_entry_no].flags &= ~WRITE;

            /* clear the Oprn exclusive flag */
            if (handle->flags & OPEN_EXC)
                pDir->dir_entry[handle->dir_entry_no].flags &= ~OPEN_EXC;

            /* return the memory block to the mem manager */
            CMIMemoryUnlock (handle->dir_tag);

            /* unlock the file handle */
            status = HandleUnlock (file_handle);

            /* CQ - 268896 : release file handle only if the file is no longer open */
            if ((status == OK) && (pDir->dir_entry[handle->dir_entry_no].no_of_opens == 0))
            {
                status = ReleseFileHandle (file_handle);
            }
        }
        else
            HandleUnlock (file_handle);
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : FMCloseAll
 *  Description   : close all open files and remove created files via task id
 *
 *  Parameters    : task_id     The id of the task to close all
 *  Changes       : None
 *  Returns       : STATUS
 *    
 ******************************************************************************/
STATUS FMCloseAll (ULONG task_id)
{
    STATUS status = OK;
    MEMORY_TAG  dir_tag;

    dir_tag = g_file_data.dir_start;

    /* scan directory struct and remove any files atatched to that task id */
    status = ScanDirForObj (dir_tag, task_id);

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : ScanDirForObj
 *  Description   : Scan a directory for objects of task id and remove
 *                  Note this recusively calls it's self for each level of dir
 *
 *  Parameters    : dir_tag     the directory to scan
 *                  task_id     The id of the task to close all
 *  Changes       : None
 *  Returns       : STATUS
 *    
 ******************************************************************************/
STATUS ScanDirForObj (MEMORY_TAG dir_tag, ULONG task_id)
{
    STATUS status;
    FM_DIRECTORY *pdir;
    UBYTE   dir_entry_no;
    BOOLEAN exit = FALSE;
    MEMORY_TAG next_dir_tag;

    /* scan the file handles and close any open files ignore errors */
    status = CMIMemoryLock (dir_tag, (void**)&pdir);

    if (status == OK)
    {
        /* look if all is well and not at end */
        while (exit == FALSE && status == OK)
        {
            /* loop through all entrys in this block */
            for (dir_entry_no = 0; dir_entry_no < FM_NO_DIR_PER_BLOCK; dir_entry_no++)
            {
                /* if file created by the Task */
                if (pdir->dir_entry[dir_entry_no].task_id == task_id)
                {
                    /* if file open then close it */
                    if (pdir->dir_entry[dir_entry_no].no_of_opens != 0)
                    {
                        /* close all handels to the object */
                        CloseObjectEntry (dir_tag, dir_entry_no);
                    }

                    /* if all is well then remove it */
                    if (status == OK)
                    {
                        /* release the dir tag */
                        CMIMemoryUnlock (dir_tag);

                        /* remove the entry */
                        RemoveDirEntry (&dir_tag, dir_entry_no);

                        /* relock the dir tag */
                        status = CMIMemoryLock (dir_tag, (void**)&pdir);
                    }
                }
                else if (pdir->dir_entry[dir_entry_no].flags & DIRECTORY)
                {
                    /* if the entry is a directory search that dir */
                    next_dir_tag = pdir->dir_entry[dir_entry_no].ram_tag;

                    /* release the dir tag */
                    CMIMemoryUnlock (dir_tag);

                    /* recursive call to check the next directory */
                    ScanDirForObj (next_dir_tag, task_id);

                    /* relock the dir tag */
                    status = CMIMemoryLock (dir_tag, (void**)&pdir);
                }

                /* stop for loop on error */
                if (status != OK)
                {
                    exit = TRUE;
                    break;
                }
            }
            
            /* if we got through the directory look at the next one on this level */
            if (status == OK && dir_entry_no == FM_NO_DIR_PER_BLOCK)
            {
                /* if the entry is a directory search that dir */
                next_dir_tag = pdir->dir_header.next_dir_tag;

                if (next_dir_tag != FM_END_OF_DIR_LIST)
                {
                    /* release the dir tag */
                    CMIMemoryUnlock (dir_tag);

                    /* point to the next dir tag */
                    dir_tag = next_dir_tag;

                    /* relock the dir tag */
                    status = CMIMemoryLock (dir_tag, (void**)&pdir);
                }
                else
                    exit = TRUE;
            }
        }
        /* return the memory block to the mem manager */
        status = CMIMemoryUnlock (dir_tag);
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : CloseObjectEntry
 *  Description   : close all file handles related to the object
 *
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : STATUS
 *    
 ******************************************************************************/
void CloseObjectEntry (MEMORY_TAG dir_tag, UBYTE dir_entry_no)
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
                /* handle points to dir entry to be removed */
                if ((handle->handle_entry[count].dir_tag == dir_tag) &&
                    (handle->handle_entry[count].dir_entry_no == dir_entry_no))
                {
                    /* update handle entry to indicate a released file */
                    handle->handle_entry[count].file_tag = REMOVED_FILE_ENTRY;
                }
            }

            /* look at the next linked handle Block or exit */
            if (next_handle_tag != NULL)
                handle_tag = next_handle_tag;
            else
                exit = TRUE;

            /* return the directory struct to the mem manager */
            status = CMIMemoryUnlock (handle_tag);

        }

    } while (exit == FALSE && status == OK);
}



