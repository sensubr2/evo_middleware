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
*  File Name           :  ffscreat.c
*  Author              :  Luc Kennedy-Lamb
*  Originated          :  16/08/2005
*
*  Description         :  FFS file creation
*                      :
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   prakashk  $$Date:   Nov 02 2006 12:35:30  $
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
 *  Function Name : ffs_CreateFile
 *  Description   : Creates a new file in the FFS volume.
 *
 *  Arguments In  : filename    Name of the file.
 *                  file_size   Byte length of the file.
 *
 *  Modifies      : file_id     Receives the file identifier for the file.
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_PARAMETER - One or more invalid parameters
 *                  FFS_ERR_OUT_OF_SPACE - No space in FFS for this file.
 *                  FFS_ERR_FILE_EXISTS - File with this name already exists.
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *
 ******************************************************************************/
FFS_ERROR ffs_CreateFile(const UBYTE *filename, const ULONG file_size,
                         USHORT *file_id)
{
    FFS_ERROR ret;
    size_t filename_length;
    ULONG header_position = 0;
    ULONG check_file_size           = 0;
    ULONG consolidation_requirement = 0;

    FFS_APIENTER(("ffs_CreateFile : Start"));

    /* Check parameters */
    if ((filename != 0) && (filename[0] != '\0')
        && (file_size > 0) && (file_id != 0)
        && ((filename_length = strlen((const char*)filename) + 1) <= FFS_MAX_FILENAME_LENGTH))
    {
        FFS_LOG(("ffs_CreateFile(filename=\"%s\", file_size=%d, *file_id=0x%08x", filename, file_size, file_id));

        /* First check if this filename is unused */
        ret = ffs_GetFileInfo(filename, file_id, &check_file_size);

        if (ret == FFS_ERR_FILE_NOT_FOUND)
        {

            consolidation_requirement = ffs_CalcConsolidationRequirement(filename, file_size);

            /* Check there is space for the new file.  This function will
             * consolidate to make room if there isn't currently enough. */
            ret = ffs_CheckSpace(FFS_BARE_SIZEOF_FILE_HEADER + filename_length, consolidation_requirement);
            if ((ret == FFS_ERR_OK) || (ret == FFS_ERR_OK_CONSOLIDATED))
            {
                FFS_FILE_JOURNAL file = {0xFF};

                /* Prepare the File Journal */
                file.journal_type = (UBYTE)FFS_JTYPE_FILE;
                file.file_id = ffs_FileIDGetFree();
                if (file.file_id != 0)
                {
                    file.file_length = file_size;
                    file.filename_length = (USHORT)filename_length;
                    file.checksum = ffs_CalcChecksum(&file.file_id,
                                                     (UBYTE*)&file.filename[0] - (UBYTE*)&file.file_id,
                                                     filename, file.filename_length);

                   /* Save to flash */
                    ret = ffs_WriteFileJournal((FFS_JOURNAL*)&file, filename, &header_position);

                    if (ret == FFS_ERR_OK)
                    {
                        /* Add new consolidation area requirements */
                        ffs_AddConsolidationRequirement(consolidation_requirement);

                        /* Save the new file_id for the caller. */
                        *file_id = file.file_id;

/* Update new file info to RAM active file list */
#ifdef FFS_READ_CACHE_ENABLE
                        ffs_AppendFileInActiveList(&file, filename, header_position);
#endif/*FFS_READ_CACHE_ENABLE*/

                    }
                }
                else
                {
                    /* No free file_id! */
                    ret = FFS_ERR_OUT_OF_SPACE;
                }
            }
        }
        else
        {
            ret = FFS_ERR_FILE_EXISTS;
        }
    }
    else
    {
        ret = FFS_ERR_PARAMETER;
    }

    FFS_APIEXIT(("ffs_CreateFile ret=%d", ret));

    return ret;
}

#endif /* FFS_USED*/

