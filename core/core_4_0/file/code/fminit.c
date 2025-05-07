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
*  File Name           :    FMInit.c
*  Author              :    A.Boden
*  Originated          :
*
*  Description         :    The file system initialisation functions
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

/*Global file data*/
FILE_INTERNAL g_file_data;

/****************************************************************************
 *
 *  Function Name : FMInit
 *  Description   : flash file initialisation function
 *
 *  Parameters    : Flash_Files     A referance to the flash files
 *  Changes       : 
 *  Returns       : STATUS
 *    
 ******************************************************************************/
STATUS FMInit (const FAT *Flash_Files)
{
    STATUS  status = OK;
    int     Retry = 0;
    ULONG   len = 0;
    FM_FILE file_handle;
    UBYTE *p_flash_obj;

    /* loop until the list is terminated with a 0L length file */
    while (Flash_Files->file_start != 0L && Retry <= MAX_RETRYS)
    {
        /* open file via name pass size of 0 */
        status = FMOpen ((UBYTE*)Flash_Files->filename, (UBYTE*)"w", &len, &file_handle, &p_flash_obj);

        if (status == OK)
        {
            /* only add the flash info to dir struct info */
            status = FileFlashWrite ((void*)Flash_Files->file_start, Flash_Files->file_length, &file_handle);

            if (status == OK)
            {
                /* close file via handle */
                status = FMClose (&file_handle);

                if (status == OK)
                {
                    /* move through the file list */
                    Flash_Files++;

                    /* reset the retry count */
                    Retry = 0;
                }
            }
        }

        /* if a problem try again or stop */
        if (status != OK)
            Retry++;
    }

    return (status);
}

/****************************************************************************
 *
 *  Function Name : InitFile
 *  Description   : initialise file globals
 *                  Note: can only be done once mem manager init complete.
 *
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : None
 *    
 ******************************************************************************/
void FMInitFile (void)
{
    /* clear memory used by ofs */
    memset (&g_file_data, 0, sizeof (g_file_data));

    CreateDirBlock (&g_file_data.dir_start, g_file_data.dir_start, FM_NO_DIR_ENTRY_NO);
    CreateHandleBlock (&g_file_data.handles_start);
}


