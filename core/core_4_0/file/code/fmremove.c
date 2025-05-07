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
*  File Name           :    FMRemove.c
*  Author              :    A.Boden
*  Originated          :
*
*  Description         :    File removal function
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
 *  Function Name : FMRemove
 *  Description   : File removal from directory tree
 *
 *  Parameters    : file_name       The name of the file including it's path
 *  Changes       :
 *  Returns       : STATUS
 *    
 ******************************************************************************/
STATUS FMRemove (const UBYTE *file_name)
{
    STATUS      status;
    MEMORY_TAG  dir_tag;
    UBYTE       dir_entry_no;
    UBYTE       file_flags;

    /* Build a file flag of read only */
    status = BuildFileFlags ((UBYTE*)"r", &file_flags);

    if (status == OK)
    {
        /* find the directory entry for the named file if present */
        status = FindFile (file_name, &file_flags, &dir_tag, &dir_entry_no);

        /* now remove the dir entry */
        if (status == OK)
            status = RemoveDirEntry (&dir_tag, dir_entry_no);
    }

    return (status);
}

