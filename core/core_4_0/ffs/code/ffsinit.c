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
*  File Name           :  ffsinit.c
*  Author              :  Luc Kennedy-Lamb
*  Originated          :  12/08/2005
*
*  Description         :  FFS initialisation.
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
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdiboot.h"
#include "hdiflash.h"

/* API includes */
#include "api_ffs.h"
#include "apitype.h"
#include "api_cmm.h"
#include "apiofs.h"

/* Intermodule includes */
#include "ffs.h"
#include "file.h"

/* Intramodule includes */
#include "ffs_int.h"
#include "ffs_tif.h"
#include "ffs_cfg.h"
#include "ffsramls.h"
#ifdef FFS_CRC_ENABLED
#include "ffsmap.h"
#endif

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

static OS_EVENT *f_operation_mutexes[eFFS_NUM_OPERATIONS];
static OS_EVENT *f_return_mutexes[eFFS_NUM_OPERATIONS];

#ifdef FFS_READ_CACHE_ENABLE
static MEMORY_TAG  f_ffs_active_list_first_file_tag   = NULL;
static MEMORY_TAG  f_ffs_active_list_last_file_tag    = NULL;
#endif /*FFS_READ_CACHE_ENABLE*/

/******************************************
 *
 * Local Functions
 *
 ******************************************/

static FFS_ERROR f_InstantiateFileManFiles(void);


/****************************************************************************
 *
 *  Function Name : FFS_Init
 *  Description   : Initialises the flash filing system ready for use.
 *                  Performs checks on the FFS volume and recovers from
 *                  any problematic state.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *
 ******************************************************************************/
FFS_ERROR FFS_Init(void)
{
    static BOOLEAN b_initialised = FALSE;
    FFS_ERROR ret = FFS_ERR_OK;

    FFS_APIENTER(("FFS_Init"));

    /* First time initialisation? */
    if (b_initialised == FALSE)
    {
        HDI_STATUS status;
        FLASH_FILE_DESCP *flash_descp_p = 0;
        USHORT i;

        b_initialised = TRUE;

        /* Create the operational mutexes */
        for (i = 0; i < (USHORT)eFFS_NUM_OPERATIONS; i++)
        {
            f_operation_mutexes[i] = OSSemCreate(1);
            f_return_mutexes[i] = OSSemCreate(0);
        }


        /* Initialise the write cache sub-component. */
        ffs_InitWriteCache();


        status = HDIGetFlashFilingDescp((void**)&flash_descp_p);
#ifdef FFS_MORE_DEBUGS
        FFS_LOG(("ffsinit.c : FFS_Init() --> HDIGetFlashFilingDescp() returned status=%d", status));
#endif
        if ((status == OK) && (flash_descp_p != 0))
        {
            int volume_count = 0;
            ULONG volume_generation = 0;
            ULONG ffs_volume_size = 0;
            FFS_VOLUME_JOURNAL *volume;
            ULONG contiguous_bytes;
            ULONG position;
            USHORT noncontiguous_address_count;


            /*******************************************/
            /* Store the address of the flash descriptor table */
            ffs_SetFlashDescriptor(flash_descp_p);

            FFS_LOG(("FFS NumSectors[%d]", flash_descp_p->sectors));
            /*******************************************/
            /* Accumulate the volume size from all sector sizes. */
            for (i = 0; i < flash_descp_p->sectors; i++)
            {
                FFS_LOG(("FFS SectorBase[0x%X]", flash_descp_p->sector_table_p[i].start_sector));
                FFS_LOG(("FFS SectorSize[0x%X]", flash_descp_p->sector_table_p[i].size_sector));
                ffs_volume_size += flash_descp_p->sector_table_p[i].size_sector;
            }

            /* Set the size of the FFS volume.
             * This only has to happen once as the flash size never changes. */
            ffs_SetFFSVolumeSize(ffs_volume_size);


            /*******************************************/
            /* Count the number of non-contiguous flash sectors.  This is used
             * to calculate the overhead used in consolidation area reservations. */
            position = 0;
            for (noncontiguous_address_count = 0; ; noncontiguous_address_count++)
            {
                contiguous_bytes = ffs_GetBytesToNextSectorWrap(position);
                if (contiguous_bytes == 0)
                {
                    break;
                }
                position += contiguous_bytes;
            }
            ffs_SetConsolidationOverhead((FFS_BARE_SIZEOF_FILE_HEADER + FFS_MAX_FILENAME_LENGTH) * noncontiguous_address_count);

#ifdef FFS_CRC_ENABLED
			if(FFS_IsVolumeVersionChanged())
			{
				FFS_StartMapper();
			}
#endif /* FFS_CRC_ENABLED */

            /*******************************************/
            /* Look for volume headers at the start of each flash sector */
            for (i = 0; i < flash_descp_p->sectors; i++)
            {
                /* Is there a volume journal here? */
                volume = (FFS_VOLUME_JOURNAL*)flash_descp_p->sector_table_p[i].start_sector;

                if (volume->journal_type == (UBYTE)FFS_JTYPE_VOLUME)
                {
                    /* Check the volume payload is intact.  We ignore any
                     * checksum failure in this type of journal. */

                    if ((memcmp(volume->signature, FFS_SIGNATURE, FFS_SIGNATURE_LENGTH) == 0)
                        && (volume->version == FFS_VOLUME_VERSION)
                        && (volume->size == ffs_volume_size)
                        && (volume->validated == 0x00))
                    {
                        FFS_LOG(("Found valid volume starting at sector index %d", i));

                        /* We found a valid volume payload. */
                        volume_count++;

                        /* If this is not the first volume found, check if this
                         * new found volume is newer.  This very rare occasion
                         * happens during a power failure during consolidation.
                         * 3 or more FFS volumes should never occur, but we handle
                         * this anyway. */
                        if ((volume_count == 1)
                            || (volume->generation_number - volume_generation == 1))
                        {
                            volume_generation = volume->generation_number;

                            /* Set this sector as the volume base sector */
                            ffs_SetFFSVolumeBaseFlashSector(i);
                        }
                    }

                }
            }

            /* Were no FFS volumes found? */
            if (volume_count == 0)
            {
                /* Start from a freshly formatted FFS volume */
                ret = ffs_Format();
            }
            else
            {
                /* Parse the existing FFS volume */
                ret = ffs_ParseVolume();

                if (ret == FFS_ERR_OK)
                {
                    /* Instantiate all FFS files in the FILE (FM) component. */
                    ret = f_InstantiateFileManFiles();
                }
#ifdef FLASH_CORRUPTION_FORCE_FORMAT
                else if(ret == FFS_ERR_FILE)
                {
                    ret = ffs_Format();
                }
                else
                {
                    /* Do nothing */
                }
#endif /* FLASH_CORRUPTION_FORCE_FORMAT */

            }
        }
        else
        {
            ret = FFS_ERR_FLASH_FAILED;
        }
    }

    FFS_APIEXIT(("FFS_Init ret=%d", ret));

    return ret;
}


/****************************************************************************
 *
 *  Function Name : ffs_ParseVolume
 *  Description   : Parses the FFS volume.  This function is called to
 *                  mount a volume ready for read/write access.  It is called
 *                  during initialisation of existing volumes and after
 *                  a format operation.
 *                  All journals are read to do the following:
 *                      1. Find the highest used file_id.
 *                      2. Find the next volume write position.
 *                      3. Calculate the consolidation area size.
 *                      4. Erase any data not associated with the volume.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *
 ******************************************************************************/
FFS_ERROR ffs_ParseVolume(void)
{
    FFS_ERROR ret = FFS_ERR_OK;
    ULONG position;
    FFS_JOURNAL *header;
    ULONG consolidation_requirement;
    UBYTE *address;
    ULONG byte_length;
    BOOLEAN consolidation_performed = FALSE;

#ifdef FLASH_CORRUPTION_FORCE_FORMAT
    BOOLEAN continue_flag = TRUE;
#endif /* FLASH_CORRUPTION_FORCE_FORMAT */

#ifdef FFS_READ_CACHE_ENABLE
    ULONG header_position           = 0;
    BOOLEAN first_file_jour_found   = FALSE;
    USHORT last_read_file_id        = 0;
    FFS_ACTIVE_FILES_RAM_LIST       file_Info = {0};
    MEMORY_TAG                      tag_found = NULL;
#endif/*FFS_READ_CACHE_ENABLE*/

#ifdef FFS_DEBUG
    ULONG read_offset = 0;
#endif

    FFS_APIENTER(("FFS_ParseVolume"));

    /* Reset the consolidation requirements */
    ffs_ResetConsolidationRequirements();

    /* Clear the used file_id table */
    ffs_FileIDClearAll(FALSE);

    /* Read the first journal */
    header = ffs_ReadJournal(TRUE);
    while (header != 0)
    {
#ifdef FFS_TIF_DEBUG
        ffstif_NotifyJournal(header->journal_type, ffs_GetJournalLength(header), read_offset, ffs_MapVolumePositionToAddress(read_offset), ffs_GetLastReadFileID());
#endif /* FFS_TIF_DEBUG */

        switch (header->journal_type)
        {
        case FFS_JTYPE_VOLUME:
#ifdef FFS_MORE_DEBUGS
            FFS_LOG(("ffsinit.c : FFS_ParseVolume : adding volume length : %d into Cons Req ",FFS_BARE_SIZEOF_VOLUME_HEADER));
#endif
            ffs_AddConsolidationRequirement(FFS_BARE_SIZEOF_VOLUME_HEADER);
            break;

        case FFS_JTYPE_FILE:
            /* Is this a file header and checksum validated? */
            if (ffs_VerifyChecksum(header) == TRUE)
            {
                ffs_FileIDSetState(header->file.file_id, TRUE);

#ifdef FLASH_CORRUPTION_FORCE_FORMAT
                if((header->file.filename_length > FFS_MAX_FILENAME_LENGTH)
                    ||(header->file.file_length > ffs_GetFFSVolumeSize()))
                {
                    continue_flag = FALSE;
                    ret = FFS_ERR_FILE;
                    break;
                }
#endif /* FLASH_CORRUPTION_FORCE_FORMAT */

                /* Add the consolidation requirement for this file */
                consolidation_requirement = ffs_CalcConsolidationRequirement(header->file.filename, header->file.file_length);

#ifdef FFS_MORE_DEBUGS
                FFS_LOG(("ffsinit.c : FFS_ParseVolume : adding file length : %d calculated cons req : %d into Cons Req",header->file.file_length, consolidation_requirement));
#endif                
                ffs_AddConsolidationRequirement(consolidation_requirement);

#ifdef FFS_READ_CACHE_ENABLE
                /* CQ 1291189 */
                if(FFS_ERR_FILE_NOT_FOUND == ffs_FindFileFromActiveList(header->file.file_id, NULL, &file_Info, &tag_found))
                {
                    first_file_jour_found = TRUE;
                    ffs_AppendFileInActiveList(&header->file, header->file.filename, header_position);
                    last_read_file_id = header->file.file_id;
                }
                else
                {
                    FFS_LOG(("\nffsinit.c : FFS_ParseVolume : file %s already added into active file list \n",header->file.filename));
                }
#endif /*FFS_READ_CACHE_ENABLE*/

            }
            break;

#ifdef FFS_READ_CACHE_ENABLE
        case FFS_JTYPE_FILE_DATA:
            /* To save unnecessary searching time at the bootup, where the flash contains lot of deleted file data @ begining */
            if (first_file_jour_found == TRUE)
            {
                ffs_SetDataOffsetInActiveList(header->file_data.file_id, header_position);
            }
            break;

        case FFS_JTYPE_COMPACT_FILE_DATA:
            /* To save unnecessary searching time at the bootup, where the flash contains lot of deleted file data @ begining */
            if (first_file_jour_found == TRUE)
            {
                ffs_SetDataOffsetInActiveList(last_read_file_id, header_position);
            }
            break;

        case FFS_JTYPE_DELETED_FILE:
            last_read_file_id = header->file.file_id;
            break;
#endif /*FFS_READ_CACHE_ENABLE*/

        default:
            ;
        }

#ifdef FLASH_CORRUPTION_FORCE_FORMAT
        if(continue_flag == FALSE)
        {
            break;
        }
#endif /* FLASH_CORRUPTION_FORCE_FORMAT */

#ifdef FFS_DEBUG
        read_offset = ffs_GetJournalReadPosition();
#endif

#ifdef FFS_READ_CACHE_ENABLE
        header_position = ffs_GetJournalReadPosition();
#endif /*FFS_READ_CACHE_ENABLE*/

        /* Read the next journal */
        header = ffs_ReadJournal(FALSE);
    }

#ifdef FLASH_CORRUPTION_FORCE_FORMAT
    if(continue_flag == TRUE)
#endif /* FLASH_CORRUPTION_FORCE_FORMAT */
    {
    /* The last journal has been read out, so the current journal
     * read position is used as the next journal write position. */
    position = ffs_GetJournalReadPosition();
    ffs_SetJournalWritePosition(position);

    /* Set the last written file_id to match the last read file_id from
     * parsing the volume. */
    ffs_SetLastWrittenFileID(ffs_GetLastReadFileID(), ffs_GetLastReadDataOffset());


    /**************************************************************
     * Check the rest of the volume is erased.  There may be some *
     * data programmed in from an old consolidation attempt.      */

    /* Is the write position mid-sector? */
    position = ffs_GetJournalWritePosition();
    address = ffs_MapVolumePositionToAddress(position);
    if (address != ffs_GetSectorBaseAddress(address))
    {
        byte_length = ffs_GetBytesToNextSector(position);

        /* Scan for non-FF bytes */
        while (byte_length--)
        {
            if (*address++ != 0xFF)
            {
                /* This is a serious problem because data has been found
                 * in a used flash sector.  We are unable to erase the flash
                 * sector and therefore forced to perform a consolidation. */
                FFS_LOG(("Non-FF data found in a sector shared with the volume. Must perform consolidation."));
                ret = ffs_Consolidate(TRUE);
                consolidation_performed = TRUE;
                break;
            }
            position++;
        }
    }

    /* Check all other sectors and erase them if not all set to FF. */
    if (consolidation_performed == FALSE)
    {
        ULONG bytes_remaining;

        byte_length = ffs_GetBytesToNextSector(position);

        while (byte_length > 0)
        {
            address = ffs_MapVolumePositionToAddress(position);
            bytes_remaining = byte_length;

            /* Scan for non-FF bytes */
            while (bytes_remaining--)
            {
                if (*address != 0xFF)
                {
                    ULONG authorisation;
                    HDI_STATUS status;

                    FFS_LOG(("Non-FF data found at 0x%08x in unused sector.  Erasing sector.", address));

                    status = HDIGetFlashAuthorisation(&authorisation);
#ifdef FFS_MORE_DEBUGS
                    FFS_LOG(("ffsinit.c : FFS_ParseVolume : HDIGetFlashAuthorisation() returned status=%d", status));
#endif
                    if (status != OK)
                    {
                        ret = FFS_ERR_FLASH_FAILED;
                        break;
                    }

                    /* Non-FF data found.  Erase this sector. */
                    status = HDIEraseSector(ffs_GetSectorBaseAddress(address), authorisation);
#ifdef FFS_MORE_DEBUGS
                    FFS_LOG(("ffsinit.c : FFS_ParseVolume : HDIEraseSector() returned status=%d\n", status));
#endif
                    if (status != OK)
                    {
                        ret = FFS_ERR_FLASH_FAILED;
                        ffs_SetFlashDeviceFailureFlag();
                        break;
                    }

                    break;
                }
                address++;
            }

            position += byte_length;
            byte_length = ffs_GetBytesToNextSector(position);
        }
    }

    }

    FFS_APIEXIT(("FFS_ParseVolume ret=%d", ret));

    return ret;
}


/****************************************************************************
 *
 *  Function Name : ffs_WaitOnMutex
 *  Description   : Waits on the specified mutex until it becomes available.
 *
 *  Arguments In  : operation   FFS API operation constant.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK          Success
 *                  FFS_ERR_TIMEOUT     Timeout on mutex
 *
 ******************************************************************************/
FFS_ERROR ffs_WaitOnMutex(const FFS_OPERATION operation)
{
    FFS_ERROR ret;
    UBYTE ubError;

    OSSemPend(f_operation_mutexes[operation], OS_NO_TIMEOUT, &ubError);

    if (ubError == OK)
    {
        ret = FFS_ERR_OK;
    }
    else
    {
        ret = FFS_ERR_TIMEOUT;
    }

    return ret;
}


/****************************************************************************
 *
 *  Function Name : ffs_ReleaseMutex
 *  Description   : Releases the specified mutex allowing a waiting mutex
 *                  caller to run.
 *
 *  Arguments In  : operation   FFS API operation constant.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK          Success
 *                  FFS_ERR_TIMEOUT     Timeout on mutex
 *
 ******************************************************************************/
FFS_ERROR ffs_ReleaseMutex(const FFS_OPERATION operation)
{
    FFS_ERROR ret;
    OS_STATUS status;

    status = OSSemPost(f_operation_mutexes[operation]);

    if (status == OK)
    {
        ret = FFS_ERR_OK;
    }
    else
    {
        ret = FFS_ERR_TIMEOUT;
    }

    return ret;
}


/****************************************************************************
 *
 *  Function Name : ffs_WaitOnReturnMutex
 *  Description   : Waits on the specified mutex until it becomes available.
 *                  Used for blocking a public API caller until the return
 *                  code is available.
 *
 *  Arguments In  : operation   FFS API operation constant.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK          Success
 *                  FFS_ERR_TIMEOUT     Timeout on mutex
 *
 ******************************************************************************/
FFS_ERROR ffs_WaitOnReturnMutex(const FFS_OPERATION operation)
{
    FFS_ERROR ret;
    UBYTE ubError;

    OSSemPend(f_return_mutexes[operation], OS_NO_TIMEOUT, &ubError);

    if (ubError == OK)
    {
        ret = FFS_ERR_OK;
    }
    else
    {
        ret = FFS_ERR_TIMEOUT;
    }

    return ret;
}


/****************************************************************************
 *
 *  Function Name : ffs_ReleaseReturnMutex
 *  Description   : Releases the specified mutex allowing a waiting mutex
 *                  caller to run.
 *                  Used for unblocking a public API caller when the return
 *                  code is available.
 *
 *  Arguments In  : operation   FFS API operation constant.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK          Success
 *                  FFS_ERR_TIMEOUT     Timeout on mutex
 *
 ******************************************************************************/
FFS_ERROR ffs_ReleaseReturnMutex(const FFS_OPERATION operation)
{
    FFS_ERROR ret;
    OS_STATUS status;

    status = OSSemPost(f_return_mutexes[operation]);

    if (status == OK)
    {
        ret = FFS_ERR_OK;
    }
    else
    {
        ret = FFS_ERR_TIMEOUT;
    }

    return ret;
}


/****************************************************************************
 *
 *  Function Name : f_InstantiateFileManFiles
 *  Description   : All files in the FFS volume are created in the FILE MAN
 *                  component.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK              Success
 *                  FFS_ERR_OUT_OF_SPACE    Error creating file in FILE MAN
 *
 ******************************************************************************/
FFS_ERROR f_InstantiateFileManFiles(void)
{
    FFS_ERROR ret = FFS_ERR_OK;

#ifdef FFS_INSTANTIATE_FILEMAN_FILES

    FFS_JOURNAL *header;
    FM_FILE fm_id;
    UBYTE *buf;
    STATUS status;

    header = ffs_ReadJournal(TRUE);
    while (header != 0)
    {
        if ((header->journal_type == FFS_JTYPE_FILE)
            && (ffs_VerifyChecksum(header) == TRUE))
        {
            status = FMInstantiateFlashFile(header->file.filename,
                                               header->file.file_length,
                                               header->file.file_id,
                                               &buf,
                                               &fm_id);
            if (status == OK)
            {
                FFS_ERROR err;
                ULONG position;
                BOOLEAN error_free;

                /* Keep a backup copy of the current read position for
                 * restoring later. */
                position = ffs_GetJournalReadPosition();

                /* Read in the entire file. */
                err = ffs_ReadFile(header->file.file_id,
                                   0,
                                   buf,
                                   header->file.file_length);
                if (err != FFS_ERR_OK)
                {
                    FFS_LOG(("Error reading file %s", header->file.filename));

                    /* We continue on to the next file regardless. */
                }
                if (err == FFS_ERR_OK)
                {
                    error_free = TRUE;
                }
                else
                {
                    error_free = FALSE;
                }
                FMFinaliseFlashFile(&fm_id, error_free);

                /* Restore position */
                ffs_SetJournalReadPosition(position);
            }
            else
            {
                ret = FFS_ERR_OUT_OF_SPACE;
                break;
            }
        }

        header = ffs_ReadJournal(FALSE);
    }

#endif /* FFS_INSTANTIATE_FILEMAN_FILES */

    return ret;
}

#ifdef FFS_READ_CACHE_ENABLE

/****************************************************************************
 *
 *  Function Name : ffs_ActiveFileListLink
 *  Description   :  linking the new element (file journal) to the existing Active file List in RAM.
 *
 *
 *  Arguments In  : new_file_in     new node to be added to list.
 *                      new_tag_in          tag obtained on CMIMemoryRequest().
 *
 *  Modifies      : f_ffs_active_list_first_file_tag          if the list is empty.
 *                  f_ffs_active_list_last_file_tag               if the list contains more than one element atleast.
 *
 *  Returns       : OK          Success
 *                  NOT_OK     if failed while lock or unlock CMI memory.
 *
 ******************************************************************************/
STATUS ffs_ActiveFileListLink (FFS_ACTIVE_FILES_RAM_LIST* new_file_in, MEMORY_TAG new_tag_in)
{
    FFS_ACTIVE_FILES_RAM_LIST*  last_file = NULL;
    STATUS                      status = NOT_OK;
    MEMORY_TAG                  tag = f_ffs_active_list_last_file_tag;

    FFS_LOG(("ffs_ActiveFileListLink Enter"));

    if ((new_file_in != NULL) && (new_tag_in != NULL))
    {
        if (tag != NULL) /* List is not empty */
        {
             status = CMIMemoryLock(tag, (void **)&last_file);
             if (status == OK)
             {
                last_file->next_tag = new_tag_in;
                new_file_in->prev_tag = tag;
                new_file_in->next_tag = NULL;

                status = CMIMemoryUnlock(tag);
                f_ffs_active_list_last_file_tag = new_tag_in;
                FFS_LOG(("ffs_ActiveFileListLink New Element Linked successfully"));
             }
             else
             {
                status = NOT_OK; /* Failed to lock */
             }
        }
        else /* List was empty */
        {
            FFS_LOG(("ffs_ActiveFileListLink List Empty-New Element Linked"));
            f_ffs_active_list_first_file_tag = f_ffs_active_list_last_file_tag = new_tag_in;
            new_file_in->prev_tag = NULL;
            new_file_in->next_tag = NULL;
            status = OK;
        }
    }
    FFS_LOG(("ffs_ActiveFileListLink Completed status[%d]", status));
    return(status);
}

/****************************************************************************
 *
 *  Function Name : ffs_AppendFileInActiveList
 *  Description   :  Adding the new element (file journal) to the existing Active file List in RAM.
 *
 *
 *  Arguments In  : file_jour_in    ptr to the file journal to be added in the list as new.
 *         filename_in      name of the file whose file journal has to be aded in the RAM active list.
 *                      file_offset_in   offset of the file jorunal where it is actually starts at the flash.
 *
 *  Modifies      :
 *
 *  Returns       : OK          Success
 *                  NOT_OK     if failed while lock or unlock CMI memory.
 *
 ******************************************************************************/
STATUS ffs_AppendFileInActiveList(const FFS_FILE_JOURNAL* file_jour_in, const UBYTE *filename_in, const ULONG file_offset_in)
{
    FFS_ACTIVE_FILES_RAM_LIST*  new_file = NULL;
    MEMORY_TAG                  new_tag = NULL;
    STATUS                      status = NOT_OK;

    if ((filename_in != NULL) && (filename_in[0] != '\0')
            && (file_jour_in != NULL)
            && ((strlen((const char*)filename_in) + 1) <= FFS_MAX_FILENAME_LENGTH))
    {
         FFS_LOG(("ffs_AppendFileInActiveList Enter filename[%s]", filename_in));

         status = CMIMemoryRequest(&new_tag, NO_DISCARD, sizeof(FFS_ACTIVE_FILES_RAM_LIST));
         if (status == OK)
         {
             /* Now try to create and link object */
             status = CMIMemoryLock(new_tag, (void **)&new_file);
             if (status == OK)
             {
                 if (ffs_ActiveFileListLink(new_file, new_tag) == OK)
                 {
                     status = OK;
                 }
                 else
                 {
                     status = CMIMemoryUnlock(new_tag);
                     status = CMIMemoryRelease(&new_tag);
                 }
             }
             else
             {
                 status = CMIMemoryRelease(&new_tag);
             }
         }

         if ((new_file != NULL) && (status == OK))
         {
            memcpy(&new_file->file_journal, file_jour_in, sizeof(FFS_FILE_JOURNAL));


            if(file_jour_in->filename_length > FFS_MAX_FILENAME_LENGTH)
            {
                memcpy(new_file->file_journal.filename, filename_in, FFS_MAX_FILENAME_LENGTH);
                new_file->file_journal.filename[FFS_MAX_FILENAME_LENGTH - 1] = '\0';
            }
            else
            {
            memcpy(new_file->file_journal.filename, filename_in, file_jour_in->filename_length);
            }
            new_file->offset.file_journal_offset = file_offset_in;
            new_file->offset.first_data_journal_offset = FFS_INVALID_FIRST_DATA_JOURNAL_OFFSET;
            CMIMemoryUnlock(new_tag);
            FFS_LOG(("ffs_AppendFileInActiveList New element added in active list"));
            FFS_LOG(("ffs_AppendFileInActiveList filename[%s] file offset : %d", filename_in, file_offset_in));
         }
    }
    FFS_LOG(("ffs_AppendFileInActiveList Completed status[%d]", status));
    return(status);
}

/****************************************************************************
 *
 *  Function Name : ffs_FindFileFromActiveList
 *  Description   : to find a particular file in the ActiveFile List in RAM either by using file_id or fileanme or both.
 *
 *
 *  Arguments In  : file_id_in      file id of the file to be identified.
 *                      filename_in      file name of the file to be identified.
 *
 *  Modifies      : file_info_out       receives file journal info & file journal and first data jorunal offset in flash, if the file identified.
 *                      tag_found_out       receives the memory tag value of the element if the file identified.
 *
 *  Returns       : FFS_ERR_OK          Success
 *                  FFS_ERR_FILE_NOT_FOUND     if the reequested file does not exist in the list.
 *                  FFS_ERR_PARAMETER if the input arugument is invalid.
 *
 ******************************************************************************/
FFS_ERROR ffs_FindFileFromActiveList(const USHORT file_id_in
                                  , const UBYTE* filename_in
                                  , FFS_ACTIVE_FILES_RAM_LIST* file_info_out
                                  , MEMORY_TAG* tag_found_out)
{
    FFS_ACTIVE_FILES_RAM_LIST*  file = NULL;
    STATUS                      status = OK;
    FFS_ERROR                   ret = FFS_ERR_OK;
    MEMORY_TAG                  next_tag = NULL;
    MEMORY_TAG                  tag = f_ffs_active_list_first_file_tag;
    BOOLEAN                     is_found = FALSE;

    FFS_LOG(("ffs_FindFileFromActiveList Enter"));

    /*List is empty, return immediately*/
    if (tag != NULL)
    {
        /* First priority is to search based on file_id, since it will take lesser time than strcmp() */
        if ((filename_in != NULL) && (filename_in[0] != '\0'))
        {
            if ((strlen((const char*)filename_in) + 1) <= FFS_MAX_FILENAME_LENGTH)
            {
                /* Search requested is based on file_name */
                FFS_LOG(("ffs_FindFileFromActiveList Search based on file_name[%s]", filename_in));
                while ((tag != NULL ) && (status == OK))
                {
                    status = CMIMemoryLock(tag, (void **)&file);
                    if (status == OK)
                    {
                        if (strcmp((const char*)filename_in, (const char*)file->file_journal.filename) == 0)
                        {
                            is_found = TRUE;
                            if ((file_info_out != NULL) && (tag_found_out != NULL))
                            {
                                *tag_found_out = tag;
                                memcpy(file_info_out, file, (sizeof(FFS_ACTIVE_FILES_RAM_LIST) - FFS_MAX_FILENAME_LENGTH));
                                strcpy((char*)file_info_out->file_journal.filename, (char*)file->file_journal.filename);
                                status = CMIMemoryUnlock(tag);
                                FFS_LOG(("ffs_FindFileFromActiveList Requested file identified"));
                                break;
                            }
                            else
                            {
                                FFS_LOG(("ffs_FindFileFromActiveList Bad input parameter"));
                                status = CMIMemoryUnlock(tag);
                                ret = FFS_ERR_PARAMETER;
                                break;
                            }
                        }
                        next_tag = file->next_tag;
                        status = CMIMemoryUnlock(tag);
                        tag = next_tag;
                    }
                    else
                    {
                        FFS_LOG(("ffs_FindFileFromActiveList Error while access CMI memory"));
                        status = NOT_OK;
                    }
                }
            }
            else
            {
                ret = FFS_ERR_PARAMETER;
            }
        }
        else
        {
            /* File_name is invalid, that means search requested is based on file_id */
            FFS_LOG(("ffs_FindFileFromActiveList Search based on file_id[%u]", file_id_in));
            while ((tag != NULL ) && (status == OK))
            {
                status = CMIMemoryLock(tag, (void **)&file);
                if (status == OK)
                {
                    if (file_id_in == file->file_journal.file_id)
                    {
                        is_found = TRUE;
                        if ((file_info_out != NULL) && (tag_found_out != NULL))
                        {
                            *tag_found_out = tag;
                            memcpy(file_info_out, file, (sizeof(FFS_ACTIVE_FILES_RAM_LIST) - FFS_MAX_FILENAME_LENGTH));
                            strcpy((char*)file_info_out->file_journal.filename, (char*)file->file_journal.filename);
                            status = CMIMemoryUnlock(tag);
                            FFS_LOG(("ffs_FindFileFromActiveList Requested file identified"));
                            break;
                        }
                        else
                        {
                            status = CMIMemoryUnlock(tag);
                            ret = FFS_ERR_PARAMETER;
                            FFS_LOG(("ffs_FindFileFromActiveList Bad input parameter"));
                            break;
                        }
                    }
                    next_tag = file->next_tag;
                    status = CMIMemoryUnlock(tag);
                    tag = next_tag;
                }
                else
                {
                    FFS_LOG(("ffs_FindFileFromActiveList Error while access CMI memory"));
                    status = NOT_OK;
                }
            }

        }

        if (is_found == FALSE)
        {
            if (ret != FFS_ERR_PARAMETER)
            {
                FFS_LOG(("ffs_FindFileFromActiveList Requested file not identified"));
                ret = FFS_ERR_FILE_NOT_FOUND;
            }
        }
    }
    else
    {
        FFS_LOG(("ffs_FindFileFromActiveList List is Empty, Abort search"));
        ret = FFS_ERR_FILE_NOT_FOUND;
    }
    FFS_LOG(("ffs_FindFileFromActiveList Exit-ret[%u]", ret));
    return ret;
}

/****************************************************************************
 *
 *  Function Name : ffs_DeleteFileFromActiveList
 *  Description   : to delete a particular file from the ActiveFile List in RAM either by using fileanme.
 *
 *
 *  Arguments In  : filename_in      name of the file to be deleted.
 *
 *
 *  Modifies      : file_offset_out      reeceives file journal offset in flash of the requested file if the requesteed file exist in list.
 *
 *
 *  Returns       : FFS_ERR_OK          Success
 *                  FFS_ERR_FILE_NOT_FOUND     if the reequested file does not exist in the list.
 *                  FFS_ERR_PARAMETER if the input arugument is invalid.
 *
 ******************************************************************************/
FFS_ERROR ffs_DeleteFileFromActiveList(const UBYTE* filename_in, ULONG *file_offset_out)
{
    FFS_ACTIVE_FILES_RAM_LIST   file_Info = {0};
    MEMORY_TAG                  tag_found = NULL;
    FFS_ERROR                   ret = FFS_ERR_OK;
    STATUS                      status = OK;
    FFS_ACTIVE_FILES_RAM_LIST   *file_to_remove = NULL, *next_file = NULL, *prev_file = NULL;

    FFS_LOG(("ffs_DeleteFileFromActiveList Enter"));

    if ((filename_in != NULL) && (filename_in[0] != '\0')
        && (file_offset_out != NULL)
        && ((strlen((const char*)filename_in) + 1) <= FFS_MAX_FILENAME_LENGTH))
    {
        ret = ffs_FindFileFromActiveList((USHORT)FFS_INVALID_FILE_ID, filename_in, &file_Info, &tag_found);
        if((ret == FFS_ERR_OK) && (tag_found != NULL))
        {
            status = CMIMemoryLock(tag_found, (void **)&file_to_remove);
            if (status == OK) /* Lock on the object to remove */
            {
                /* Is the first element of the list the one to remove? */
                if (tag_found == f_ffs_active_list_first_file_tag)
                {
                    FFS_LOG(("ffs_DeleteFileFromActiveList -Need to remove first element in the list"));
                    f_ffs_active_list_first_file_tag = file_to_remove->next_tag;
                    status = CMIMemoryLock(file_to_remove->next_tag, (void **)&next_file);
                    if (status == OK)
                    {
                        next_file->prev_tag = NULL;
                        status = CMIMemoryUnlock(file_to_remove->next_tag);
                    }

                }
                /* Is the last element of the list the one to remove? */
                else if (tag_found == f_ffs_active_list_last_file_tag)
                {
                    FFS_LOG(("ffs_DeleteFileFromActiveList -Need to remove last element in the list"));
                    f_ffs_active_list_last_file_tag = file_to_remove->prev_tag;
                    status = CMIMemoryLock(file_to_remove->prev_tag, (void **)&prev_file);
                    if (status == OK)
                    {
                        prev_file->next_tag = NULL;
                        status = CMIMemoryUnlock(file_to_remove->prev_tag);
                    }

                }
                /* File in middle gets removed - sort out it's next and previous tags */
                else
                {
                    FFS_LOG(("ffs_DeleteFileFromActiveList -Need to remove middle element in the list"));
                    /* Lock on the file previous to the one to remove */
                    status = CMIMemoryLock(file_to_remove->prev_tag, (void **)&prev_file);
                    if (status == OK)
                    {
                        prev_file->next_tag = file_to_remove->next_tag;
                        status = CMIMemoryUnlock(file_to_remove->prev_tag);
                    }

                    /* Lock on the file next to the one to remove */
                    status = CMIMemoryLock(file_to_remove->next_tag, (void **)&next_file);
                    if (status == OK)
                    {
                        next_file->prev_tag = file_to_remove->prev_tag;
                        status = CMIMemoryUnlock(file_to_remove->next_tag);
                    }

                }

                status = CMIMemoryUnlock(tag_found);
                /* If everything was ok, we can release the memory */
                if (status == OK)
                {
                    FFS_LOG(("ffs_DeleteFileFromActiveList -Deallocate Memory"));
                    status = CMIMemoryRelease(&tag_found);
                    /* Assign file journal offset to the user arg */
                    *file_offset_out = file_Info.offset.file_journal_offset;
                    /* If first element is NULL. Obivisiously the last element also NULL */
                    if (f_ffs_active_list_first_file_tag == NULL)
                    {
                        /* Sequence:
                        1. open a file and write some data and then delete the file.
                        2. Again open a file (may be with same name).
                        3. ffs_ActiveFileListLink() fails since f_ffs_active_list_last_file_tag holds the previous value.
                        */
                        f_ffs_active_list_last_file_tag = NULL;
                        FFS_LOG(("ffs_DeleteFileFromActiveList -Active List Empty"));
                    }
                }

            }

        }

        if ( status != OK)
        {
            FFS_LOG(("ffs_DeleteFileFromActiveList Error while access CMI memory"));
            ret = FFS_ERR_FILE;
        }
    }
    else
    {
        FFS_LOG(("ffs_DeleteFileFromActiveList FFS_ERR_PARAMETER"));
        ret = FFS_ERR_PARAMETER;
    }

    FFS_LOG(("ffs_DeleteFileFromActiveList Exit ret[%d]", ret));
    return ret;
}

/****************************************************************************
 *
 *  Function Name : ffs_FlushActiveList
 *  Description   : to delete all the elements in the active list and de-allocate the memory which was allocated during append.
 *
 *
 *  Arguments In  :  void
 *
 *
 *  Modifies      : f_ffs_active_list_first_file_tag      set null, to indicate list is empty.
 *                      f_ffs_active_list_last_file_tag       set null, to indicate list is empty.
 *
 *  Returns       : OK          Success
 *                  NOT_OK      failed while lock or unlock CMI memory.
 *
 *
 ******************************************************************************/
STATUS ffs_FlushActiveList(void)
{
    FFS_ACTIVE_FILES_RAM_LIST*  file_info = NULL;
    MEMORY_TAG                  file_to_remove_tag = NULL;
    MEMORY_TAG                  tag = f_ffs_active_list_first_file_tag;
    STATUS                      status = OK;

    FFS_LOG(("ffs_FlushActiveList Enter-first_tag value[0x%X]", tag));
    while ((tag != NULL ) && (status == OK))
    {
        status = CMIMemoryLock(tag, (void **)&file_info);
        if (status == OK)
        {
            file_to_remove_tag = tag;
            tag = file_info->next_tag;
            FFS_LOG(("ffs_FlushActiveList file deleted[%s]", file_info->file_journal.filename));
            FFS_LOG(("ffs_FlushActiveList tag deleted[0x%X]", file_to_remove_tag));
            status = CMIMemoryUnlock(file_to_remove_tag);
            status = CMIMemoryRelease(&file_to_remove_tag);

        }
    }

    if (status == OK)
    {
        f_ffs_active_list_first_file_tag = f_ffs_active_list_last_file_tag = NULL;
        FFS_LOG(("ffs_ActiveFileList is Empty"));
    }
    FFS_LOG(("ffs_FlushActiveList Exit-status[%d]", status));
    return(status);
}

/****************************************************************************
 *
 *  Function Name : ffs_SetDataOffsetInActiveList
 *  Description   :  to update the first data journal flash start position to ActiveFileList in RAM.
 *
 *
 *  Arguments In  : file_id_in              file identifier to which the offset to be set.
 *                          data_offset_in      first data journal offset in flash.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK          Success
 *                  FFS_ERR_FILE_NOT_FOUND if the file does not exist in the list.
 *                  FFS_ERR_FILE      failed while lock or unlock CMI memory.
 *
 ******************************************************************************/
FFS_ERROR ffs_SetDataOffsetInActiveList(const USHORT file_id_in, ULONG data_offset_in)
{
    FFS_ACTIVE_FILES_RAM_LIST   file_Info = {0};
    MEMORY_TAG                  tag_found = NULL;
    FFS_ERROR                   ret = FFS_ERR_OK;
    STATUS                      status = OK;
    FFS_ACTIVE_FILES_RAM_LIST*  file_to_update = NULL;

    FFS_LOG(("ffs_SetDataOffsetInActiveList Enter file_id_in[%u] data_offset_in[%u]", file_id_in, data_offset_in));
    ret = ffs_FindFileFromActiveList(file_id_in, NULL, &file_Info, &tag_found);
    FFS_LOG(("tag_found[0x%X] first_data_jour_offset[0x%X]", tag_found, file_Info.offset.first_data_journal_offset));

    if((file_Info.offset.first_data_journal_offset == FFS_INVALID_FIRST_DATA_JOURNAL_OFFSET)
        && (tag_found != NULL)
        && (ret == FFS_ERR_OK))
    {
        status = CMIMemoryLock(tag_found, (void **)&file_to_update);
        if (status == OK)
        {
            file_to_update->offset.first_data_journal_offset = data_offset_in;
            status = CMIMemoryUnlock(tag_found);
            FFS_LOG(("ffs_SetDataOffsetInActiveList updated successfully"));
        }
    }

    if (status != OK)
    {
        FFS_LOG(("ffs_SetDataOffsetInActiveList Error while access CMI memory"));
        ret = FFS_ERR_FILE;
    }

    FFS_LOG(("ffs_SetDataOffsetInActiveList Exit-ret[%d]", ret));
    return ret;
}

/****************************************************************************
 *
 *  Function Name : ffs_ActiveFileListPrint
 *  Description   : Releases the specified mutex allowing a waiting mutex
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK          Success
 *                  FFS_ERR_FILE     failed while lock or unlock CMI memory.
 *
 ******************************************************************************/
FFS_ERROR ffs_ActiveFileListPrint(void)
{
    FFS_ACTIVE_FILES_RAM_LIST*  file = NULL;
    MEMORY_TAG                  next_tag = NULL;
    MEMORY_TAG                  tag = f_ffs_active_list_first_file_tag;
    STATUS                      status = OK;
    ULONG                       num_element = 0;
    FFS_ERROR                   ret = FFS_ERR_OK;

    FFS_LOG(("Display the content of ffs_ActiveFileList"));

    while ((tag != NULL ) && (status == OK))
    {
        FFS_LOG(("Content of Element[%d]", ++num_element));
        status = CMIMemoryLock(tag, (void **)&file);
        if (status == OK)
        {
            FFS_LOG(("tag[0x%X]", tag));
            FFS_LOG(("journal_type[%u]", file->file_journal.journal_type));
            FFS_LOG(("checksum[%u]", file->file_journal.checksum));
            FFS_LOG(("file_id[%u]", file->file_journal.file_id));
            FFS_LOG(("file_length[%u]", file->file_journal.file_length));
            FFS_LOG(("filename_length[%u]", file->file_journal.filename_length));
            FFS_LOG(("filename[%s]", file->file_journal.filename));
            FFS_LOG(("file_journal_offset[%u]", file->offset.file_journal_offset));
            FFS_LOG(("first_data_journal_offset[%u]", file->offset.first_data_journal_offset));
            FFS_LOG(("next_tag[0x%X]", file->next_tag));
            FFS_LOG(("prev_tag[0x%X]", file->prev_tag));

            next_tag = file->next_tag;
            CMIMemoryUnlock(tag);
            tag = next_tag;

        }
    }

    if (status != OK)
    {
        ret = FFS_ERR_FILE;
    }
    return ret;
}


/****************************************************************************
 *
 *  Function Name : ffs_IsThisFileHasDataJournal
 *  Description   : This is used to identify whether this has any data journal 
 *                  asociated with file journal
 *
 *  Arguments In  : file_id
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK          Success
 *                  FFS_ERR_END_OF_FILE     If file journal dont have data journal
 *
 ******************************************************************************/
FFS_ERROR ffs_IsThisFileHasDataJournal(const USHORT file_id)
{
    FFS_ERROR ret = FFS_ERR_OK;
    FFS_ACTIVE_FILES_RAM_LIST   file_Info = {0};
    MEMORY_TAG                  tag_found = NULL;
    
    /* Will refer only RAM list and returns the information required.Dont access the flash */
    ret = ffs_FindFileFromActiveList(file_id, (UBYTE*)"", &file_Info, &tag_found);
    if((ret == FFS_ERR_OK) && (tag_found != NULL))
    {
        if (file_Info.offset.first_data_journal_offset != FFS_INVALID_FIRST_DATA_JOURNAL_OFFSET)
        {
            FFS_LOG(("ffs_IsThisFileHasDataJournal : file id %d has DATA Journal offset 0x%x", file_id, file_Info.offset.first_data_journal_offset));
        }
        else
        {
            FFS_LOG(("%d ffs_IsThisFileHasDataJournal : FFS_ERR_END_OF_FILE - file_id %d don't have DATA JOURNAL", __LINE__,file_id));
            ret = FFS_ERR_END_OF_FILE;
        }
    }

    return ret;
}

/****************************************************************************
 *
 *  Function Name : ffs_GetNoOfActiveFilesfromReadCache
 *  Description   : This is used to get the no of active files that are matching with given dir name
 *
 *  Arguments   : In  : dir_name - Name of the dir
 *                     If dir name is specified it will look for the given directory name.
 *                     If dir name is passed as NULL, it will look for the entire FFS volume
 *                       Out : no_of_active_files - update the no of active files that are matching
 *                                                            with the given dir name.
 *  Modifies      : no_of_active_files
 *
 *  Returns       : FFS_ERR_OK          Success
 *                      FFS_ERR_FILE     If Mem lock fails
 *
 ******************************************************************************/

FFS_ERROR ffs_GetNoOfActiveFilesfromReadCache(UBYTE *dir_name, ULONG *no_of_active_files)
{
    FFS_ERROR ret_err = FFS_ERR_OK;
    FFS_ACTIVE_FILES_RAM_LIST*  file = NULL;
    MEMORY_TAG                  next_tag = NULL;
    MEMORY_TAG                  tag = f_ffs_active_list_first_file_tag;
    STATUS                      status = OK;

    FFS_LOG((" ffs_GetNoOfActiveFilesfromReadCache : START"));

    *no_of_active_files = 0;
    while ((tag != NULL ) && (status == OK))
    {
        status = CMIMemoryLock(tag, (void **)&file);

        if (status == OK)
        {
            if((NULL == dir_name) ||
                (0 == strncmp((const char *)dir_name,(const char *)file->file_journal.filename, strlen((const char *)dir_name))))
            {
                FFS_LOG((" ffs_GetNoOfActiveFilesfromReadCache : No Of Files increased [%d]",*no_of_active_files));

                (*no_of_active_files)++;
            }

            next_tag = file->next_tag;
            CMIMemoryUnlock(tag);
            tag = next_tag;
        }
        else
        {
            FFS_LOG((" ffs_GetNoOfActiveFilesfromReadCache : CMI Mem Lock Faield [%d]",status));
            ret_err = FFS_ERR_FILE;
        }
    }

    FFS_LOG((" ffs_GetNoOfActiveFilesfromReadCache : No Of Files [%d] status 0x%x ret err : 0x%x",*no_of_active_files,status,ret_err));

    return ret_err;

}


/****************************************************************************
 *
 *  Function Name : ffs_GetAllActiveFileInfofromReadCache
 *  Description   : This is used to get all the active file names that are matching with given dir name
 *
 *  Arguments In  : dir_name - Name of the dir that need to be look for.
 *                           ffs_active_file_info->p_active_file_names->no_of_active_files -
 *                             No of active files that need to look for.
 *                          If dir name is specified it will look for the given directory name.
 *                          If dir name is passed as NULL, it will look for the entire FFS volume.
 *                   Out ffs_active_file_info->p_active_file_names->file_name - Contains the name fo the files
 *                          that are matching with the dir name.
 *  Modifies      : ffs_active_file_info->p_active_file_names->file_name
 *
 *  Returns       : FFS_ERR_OK          Success
 *                      FFS_ERR_FILE     If Mem lock fails
 *
 ******************************************************************************/

FFS_ERROR ffs_GetAllActiveFileInfofromReadCache(UBYTE *dir_name, FFS_ACTIVE_FILES_INFO *ffs_active_file_info)
{
    FFS_ERROR                   ret_err = FFS_ERR_OK;
    FFS_ACTIVE_FILES_RAM_LIST*  file = NULL;
    MEMORY_TAG                  next_tag = NULL;
    MEMORY_TAG                  tag = f_ffs_active_list_first_file_tag;
    STATUS                      status = OK;
    ULONG                       file_index = 0;


    FFS_LOG((" ffs_GetAllActiveFileInfofromReadCache : No Of Files [%d] to be parsed ",ffs_active_file_info->no_of_active_files));

    while ((tag != NULL ) && (status == OK))
    {
        if(file_index >= ffs_active_file_info->no_of_active_files)
        {
            FFS_LOG((" ffs_GetAllActiveFileInfofromReadCache : Parsed the files for the given count : %d file_index :%d ",ffs_active_file_info->no_of_active_files, file_index));
            break;
        }

        status = CMIMemoryLock(tag, (void **)&file);

        if (status == OK)
        {
            if((NULL == dir_name) ||
                (0 == strncmp((const char *)dir_name,(const char *)file->file_journal.filename,strlen((const char *)dir_name))))
            {
                FFS_LOG((" ffs_GetAllActiveFileInfofromReadCache : Looking for active FFS files with Dir Name [%s]", dir_name));
                if (NULL != ffs_active_file_info->p_active_file_names)
                {
                    memcpy( ffs_active_file_info->p_active_file_names[file_index].file_name,
                            file->file_journal.filename,
                            file->file_journal.filename_length);

                    FFS_LOG((" ffs_GetAllActiveFileInfofromReadCache : Found active file [%d] name [%s]",file_index,
                        ffs_active_file_info->p_active_file_names[file_index].file_name));
                }

                file_index++;
            }
            else
            {
                FFS_LOG((" ffs_GetAllActiveFileInfofromReadCache : file_index : %d file name %s is not matching with dir name %s ",file_index,file->file_journal.filename ,dir_name));
            }

            next_tag = file->next_tag;
            CMIMemoryUnlock(tag);
            tag = next_tag;
        }
        else
        {
            FFS_LOG((" ffs_GetAllActiveFileInfofromReadCache : CMI Mem Lock Faield [%d] file index : %d ",status, file_index));
            ret_err = FFS_ERR_FILE;
        }
    }

    FFS_LOG((" ffs_GetAllActiveFileInfofromReadCache : status 0x%x ret err : 0x%x",status,ret_err));
    return ret_err;

}


/****************************************************************************
 *
 *  Function Name : ffs_DeleteAllFilesInDir_fromReadCache
 *  Description   : Deletes All files that are matching with the dir name.
 *
 *  Arguments In  : filename    Name of the dir.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FILE_NOT_FOUND - File that matches with the given dir name does not exist.
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *                  FFS_ERR_PARAMETER   - Invalid Parameter
 ******************************************************************************/
FFS_ERROR ffs_DeleteAllFilesInDir_fromReadCache(const UBYTE *dirname)
{
    static const UBYTE          f_deleted_file_journal_type = (UBYTE)FFS_JTYPE_DELETED_FILE;
    FFS_ACTIVE_FILES_RAM_LIST*  file = NULL;
    FFS_ERROR   ret = FFS_ERR_DIR_PATH_NOT_FOUND;
    ULONG       header_position = 0;
    FFS_JOURNAL *header = NULL;
    ULONG       file_offset = FFS_INVALID_FILE_JOURNAL_OFFSET;
    STATUS      status = OK;
    MEMORY_TAG  next_tag = NULL;
    MEMORY_TAG  tag = f_ffs_active_list_first_file_tag;
    ULONG consolidation_requirement = 0;

    /*List is empty, return immediately*/
    if (tag != NULL)
    {
        /* Search requested is based on file_name */
        FFS_LOG(("ffs_DeleteDir Search based on file_name[%s]", dirname));
        while ((tag != NULL ) && (status == OK))
        {
            status = CMIMemoryLock(tag, (void **)&file);
            if (status == OK)
            {
                if(((dirname[0] == '/') && (strlen((const char *)dirname) == 1) && (file->offset.file_journal_offset != FFS_INVALID_FILE_JOURNAL_OFFSET)) ||
                    ((strncmp((const char*)dirname, (const char*)file->file_journal.filename, strlen((const char *)dirname)) == 0) &&
                    ((file->offset.file_journal_offset != FFS_INVALID_FILE_JOURNAL_OFFSET))))
                {
                    FFS_LOG(("ffs_DeleteDir FILE MATCH FOUND ip %s matched %s ",dirname, (const char*)file->file_journal.filename));
                    ffs_SetJournalReadPosition(file->offset.file_journal_offset);
                    header = ffs_ReadJournal(FALSE);
                    header_position = file->offset.file_journal_offset;
                    FFS_LOG(("ffs_DeleteDir @ pos[%u] header[0x%X]", header_position, header));
                }

                next_tag = file->next_tag;
                status = CMIMemoryUnlock(tag);
                tag = next_tag;
                if(NULL != header)
                {
                    /* Is this a file header? */
                    if (header->journal_type == (UBYTE)FFS_JTYPE_FILE)
                    {
                        FFS_LOG(("ffs_DeleteDir : FILE MATCH FOUND dir name %s matched string %s",dirname,  (const char*)header->file.filename));

                        /* Change to a deleted file journal type */
                        ret = ffs_WriteAbsData(header_position, &f_deleted_file_journal_type, 1);

                        /* ULive01266838 - Only if we are able to delete file in FFS, we should delete it from active
                           file list, otherwise consolidation will fail with error file nor found, if it finds a file
                           in FFS and the same file is not there in Active file list */
                        if (FFS_ERR_OK == ret)
                        {
                            FFS_LOG(("ffs_DeleteDir() file length [%d]", header->file.file_length));
                       
                            ffs_FileIDSetState(header->file.file_id, FALSE);

                            /* Delete the RAM-copy only if the flash file delete succeed */
                            ret = ffs_DeleteFileFromActiveList((const UBYTE*)header->file.filename, &file_offset);

                            if(FFS_ERR_OK == ret)
                            {
                                consolidation_requirement = ffs_CalcConsolidationRequirement(
                                                            (const UBYTE*)header->file.filename, 
                                                            header->file.file_length);
                                
                                ffs_SubstractConsolidationRequirement(consolidation_requirement);
                            }
                        }

                        FFS_LOG(("\n ffs_DeleteDir() file %s ffs_DeleteFileFromActiveList status 0x%x\n",(const char*)header->file.filename, ret));
                    }

                    header = NULL;
                }
            }
            else
            {
                FFS_LOG(("ffs_DeleteDir Error while access CMI memory"));
                status = NOT_OK;
                ret = FFS_ERR_FILE;
            }
        }
    }
    else
    {
        FFS_LOG(("ffs_DeleteDir List is Empty, Abort search"));
        ret = FFS_ERR_FILE_NOT_FOUND;
    }

    FFS_LOG(("ffs_DeleteDir Exit-ret[%u]", ret));
    return ret;

}

#endif /*FFS_READ_CACHE_ENABLE*/

#endif /* FFS_USED*/

