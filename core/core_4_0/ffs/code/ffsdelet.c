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
*  File Name           :  ffsdelet.c
*  Author              :  Luc Kennedy-Lamb
*  Originated          :  23/08/2005
*
*  Description         :  FFS file deletion
*                      :
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   prakashk  $$Date:   Nov 02 2006 12:35:32  $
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
 *  Function Name : ffs_DeleteDir
 *  Description   : Deletes a Dir from the FFS volume.
 *                       It will delete all the files that are matching with dir name given.
 *  Arguments In  : filename    Name of the Dir.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FILE_NOT_FOUND - File that matches with the given dir name does not exist.
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *                  FFS_ERR_PARAMETER   - Invalid Parameter
 ******************************************************************************/
FFS_ERROR ffs_DeleteDir(const UBYTE *dirname)
{
#ifdef FFS_READ_CACHE_ENABLE
    return (ffs_DeleteAllFilesInDir_fromReadCache(dirname));
#else
    return FFS_ERR_NOT_SUPPORTED;
#endif
}


/****************************************************************************
 *
 *  Function Name : ffs_DeleteFile
 *  Description   : Deletes a file from the FFS volume.
 *
 *  Arguments In  : filename    Name of the file.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FILE_NOT_FOUND - File does not exist.
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *                  FFS_ERR_PARAMETER   - Invalid Parameter
 ******************************************************************************/

FFS_ERROR ffs_DeleteFile(const UBYTE *filename)
{
    FFS_ERROR                   ret = FFS_ERR_FILE_NOT_FOUND;
    ULONG                       header_position = 0;
    FFS_JOURNAL                 *header = NULL;
#ifdef FFS_READ_CACHE_ENABLE
    ULONG                       file_offset = FFS_INVALID_FILE_JOURNAL_OFFSET;
    FFS_ACTIVE_FILES_RAM_LIST   file_Info = {0};
    MEMORY_TAG                  tag_found = NULL;
#endif /*FFS_READ_CACHE_ENABLE*/
    ULONG consolidation_requirement = 0;

    /* Check parameters */
    if((filename != 0) && (filename[0] != '\0') )
    {
        FFS_APIENTER(("ffs_DeleteFile(filename=\"%s\")", filename));

        /*use the existing code as it as.dont distrub/collabs it*/
#ifdef FFS_READ_CACHE_ENABLE
        ret =  ffs_FindFileFromActiveList((USHORT)FFS_INVALID_FILE_ID, filename, &file_Info, &tag_found);
        FFS_LOG(("tag_found[0x%X] file_jour_offset[0x%X]", tag_found, file_Info.offset.file_journal_offset));

        if ((ret == FFS_ERR_OK)\
            && (tag_found != NULL)\
            && (file_Info.offset.file_journal_offset != FFS_INVALID_FILE_JOURNAL_OFFSET))
        {
            ffs_SetJournalReadPosition(file_Info.offset.file_journal_offset);
            header = ffs_ReadJournal(FALSE);
            header_position = file_Info.offset.file_journal_offset;
            FFS_LOG(("ffs_ReadJournal @ pos[%u] header[0x%X]", header_position, header));
        }
#else
         /* Read the first journal */
        header = ffs_ReadJournal(TRUE);
#endif /*FFS_READ_CACHE_ENABLE*/

        while (header != 0)
        {
            /* Is this a file header? */
            if (header->journal_type == (UBYTE)FFS_JTYPE_FILE)
            {
                /* Matching filename? */
                if (strcmp((const char*)filename, (const char*)header->file.filename) == 0)
                {
                    /* Checksum checks out? */
                    if (ffs_VerifyChecksum(header) == TRUE)
                    {
                        static const UBYTE f_deleted_file_journal_type = (UBYTE)FFS_JTYPE_DELETED_FILE;

                        /* Change to a deleted file journal type */
                        ret = ffs_WriteAbsData(header_position, &f_deleted_file_journal_type, 1);
                        if (ret == FFS_ERR_OK)
                        {

                            FFS_LOG(("ffs_DeleteFile() file length [%d]", header->file.file_length));

                            /* Tell the file_id manager of this free id */
                            ffs_FileIDSetState(header->file.file_id, FALSE);
                            /* Delete the RAM-copy only if the flash file delete succeed */
#ifdef FFS_READ_CACHE_ENABLE
                            ret = ffs_DeleteFileFromActiveList(filename, &file_offset);
#endif /*FFS_READ_CACHE_ENABLE*/

                            if(FFS_ERR_OK == ret)
                            {
                                consolidation_requirement = ffs_CalcConsolidationRequirement(filename, 
                                                            header->file.file_length);
                                
                                ffs_SubstractConsolidationRequirement(consolidation_requirement);
                            }

                        }
                        FFS_LOG(("ffs_DeleteFile() file deleted ffs_err[%d]", ret));
                        break;  /* Finished */
                    }
                }

            }
            /* Read the next journal */
            header_position = ffs_GetJournalReadPosition();
            header = ffs_ReadJournal(FALSE);
        }/*End While Loop*/
    }/*End  if((filename != 0) && (filename[0] != '\0') ) */
    else
    {
      ret = FFS_ERR_PARAMETER;
    }

    FFS_APIEXIT(("ffs_DeleteFile ret=%d", ret));
    return ret;
}

#endif /* FFS_USED*/

