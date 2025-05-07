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
*  File Name           :  ffscnsl.c
*  Author              :  Luc Kennedy-Lamb
*  Originated          :  12/08/2005
*
*  Description         :  FFS Consolidation Support.
*                      :
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
* $Revision:   1.0  $$Author:   prakashk  $$Date:   Nov 02 2006 12:35:30  $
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
#include "ffs_tif.h"
#include "ffs_cfg.h"
#include "ffsramls.h"


/******************************************
 * Constants
 ******************************************/

/******************************************
 * Global Variables
 ******************************************/

/******************************************
 * Local Variables
 ******************************************/

/* Holds the actual requirements based on the current journals */
static ULONG f_consolidation_requirements;

/* Holds the number of sectors reserved for consolidation based on the
 * number of bytes in f_consolidation_requirements. */
static USHORT f_consolidation_sectors;

/* Holds the total byte size of reserved sectors. */
static ULONG f_consolidation_current_size_of_reserved_sectors;

/* Holds the number of consolidation reservation overhead bytes.*/
static ULONG f_overhead_bytes;

/* Flags if a consolidation process has been performed. */
static BOOLEAN f_consolidation_performed_flag = FALSE;


/******************************************
 * Local Functions
 ******************************************/

static ULONG f_GetSizeOfReservedConsolidationSector(FFS_SECTOR_PLACEMENT which_sector);
static ULONG f_GetSizeOfReservedConsolidationSectorEx(USHORT which_sector);

/****************************************************************************
 *  Function Name    : ffs_Consolidate
 *  Description         : Performs a consolidation of the FFS volume, discarding any
 *                             redundant data.
 *  Arguments In      : forced      If TRUE, the consolidation is forced, despite
 *                              of whether it needs to be done or not.
 *                              If FALSE, the consolidation is only performed
 *                              if necessary.
 *  Modifies              :
 *  Returns               : FFS_ERR_OK
 *                              FFS_ERR_FLASH_FAILED - Flash device failed.
 ******************************************************************************/
FFS_ERROR ffs_Consolidate(BOOLEAN forced)
{
    FFS_ERROR ret = FFS_ERR_OK;
#ifdef FFS_READ_CACHE_ENABLE
    FFS_ERROR file_data_ret = FFS_ERR_OK;
#endif
    USHORT buffer_length;
    /* This variable was added to ffs_WriteFileJournal as it require if FFS_READ_CACHE_ENABLE defined*/
    ULONG   header_position = 0;

    /* file name ram buffer used to copy file journel file name from flash
     * to move the file journel during consolidation, this is done
     * becuase we are having restriction that during flash write we
     * can not read data from flash.
     */
    static UBYTE temp_filename[FFS_MAX_FILENAME_LENGTH];

#ifdef FFS_MORE_DEBUGS
    ULONG temp_i = 0;
    UBYTE *temp_ptr = NULL;
    int sector_Ix = 0;
#endif

#ifdef FFS_USED  /* nazeel added : to prevent a 64KB buffer from being created */

    UBYTE *buffer = ffs_GetWorkingBuffer(&buffer_length);

    FFS_APIENTER(("ffs_Consolidate(forced=%d)", forced));

    if ((buffer != 0) && (buffer_length > 0))
    {
        FFS_JOURNAL *old_volume;

        /* Is a consolidation needed?
         * Check if there have been any new journals written since the last
         * consolidation process occurred.  This is known by the volume journal
         * consolidation_position which holds the journal write position after
         * the volume was consolidated. */
        old_volume = ffs_ReadJournal(TRUE);

        if ((forced == TRUE)
            || (old_volume->volume.consolidation_position != ffs_GetJournalWritePosition()))
        {
            FLASH_FILE_DESCP *flash_desc = ffs_GetFlashDescriptor();
            USHORT old_base_flash_sector;
            USHORT new_base_flash_sector;
            FFS_VOLUME_JOURNAL new_volume;

            /* Flag that can be tested externally. */
            f_consolidation_performed_flag = TRUE;
            FFS_LOG(("ffs_Consolidate() started"));

#ifdef FFS_MORE_DEBUGS
            FFS_LOG(("ffscnsl.c : ffs_Consolidate() started", __LINE__));
#endif            
            /* Save the old volume configuration for switching later */
            old_base_flash_sector = ffs_GetFFSVolumeBaseFlashSector();

            /* Calc the new volume sector index */
            new_base_flash_sector = (old_base_flash_sector + flash_desc->sectors - f_consolidation_sectors) % flash_desc->sectors;

#ifdef FFS_MORE_DEBUGS
            FFS_LOG(("%d ffscnsl.c : ffs_Consolidate : Old_base_ix %02d, Cons_sec %02d, New_base_ix %02d", 
                                __LINE__, old_base_flash_sector, f_consolidation_sectors, new_base_flash_sector));
#endif

            /* Set the virtual flash mapping to the new sector */
            ffs_SetFFSVolumeBaseFlashSector(new_base_flash_sector);

            /* Reset the write position to start of FFS volume */
            ffs_SetJournalWritePosition(0);


            /* Initialise the FFS volume by writing a volume journal */
            new_volume.journal_type = (UBYTE)FFS_JTYPE_VOLUME;
            (void)memcpy(new_volume.signature, FFS_SIGNATURE, FFS_SIGNATURE_LENGTH);
            new_volume.version = FFS_VOLUME_VERSION;
            new_volume.generation_number = old_volume->volume.generation_number + 1;
            new_volume.size = ffs_GetFFSVolumeSize();
            new_volume.consolidation_position = 0xFFFFFFFF; /* Not set */
            new_volume.validated = 0xFF;                    /* Not set */

            ret = ffs_WriteJournal((FFS_JOURNAL*)&new_volume, 0);

            if (ret == FFS_ERR_OK)
            {
                FFS_JOURNAL *file_journal = 0;
                FFS_JOURNAL temp_file_journal;
                const ULONG smallest_compact_file_data = FFS_BARE_SIZEOF_COMPACT_FILE_DATA_HEADER + 1;
                FFS_JOURNAL journal;    /* For new writes */

                ffs_SetFFSVolumeBaseFlashSector(old_base_flash_sector);

                /* Read the first journal after the volume journal. */
                file_journal = ffs_ReadJournal(FALSE);
                while ((file_journal != 0) && (ret == FFS_ERR_OK))
                {
                    if ((file_journal->journal_type == (UBYTE)FFS_JTYPE_FILE)
                        && (ffs_VerifyChecksum(file_journal) == TRUE))
                    {
                        ULONG last_journal_read_position;
                        BOOLEAN file_is_corrupt = FALSE;

                        /* Store the journal read position so it can be restored
                         * later on. */
                        last_journal_read_position = ffs_GetJournalReadPosition();

                        /* Write the new file journal to consolidation area */
                        ffs_SetFFSVolumeBaseFlashSector(new_base_flash_sector);

                        /* Added by nazeel. to prevent reading & writing to flash simultaneously */
                        temp_file_journal = *file_journal;
                        /* copy the filename from flash to ram buffer */
                        memcpy(temp_filename, file_journal->file.filename, file_journal->file.filename_length);

                        ret = ffs_WriteFileJournal(&temp_file_journal, temp_filename, &header_position);
                        if (ret == FFS_ERR_OK)
                        {
                            ULONG file_length_remaining;
                            ULONG this_offset = 0;  /* The offset for this next
                                                     * write operation. */
                            ULONG this_length;      /* The length for this next
                                                     * write operation. */

                            file_length_remaining = file_journal->file.file_length;

/* CQ ULive01143742 */
#ifdef FFS_READ_CACHE_ENABLE
                            file_data_ret = ffs_IsThisFileHasDataJournal(file_journal->file.file_id);
                            if(FFS_ERR_OK != file_data_ret)
                            {
                                FFS_LOG(("ffscnsl.c : ffs_Consolidate : This file %d doesn't find data journal for reason 0x%x",file_journal->file.file_id, file_data_ret ));
                                /* If we didn't data journal for the file journal dont write anything buy making file_length_remaining as 0, 
                                                            just skip and go and proceed to read next file journal */
                                file_length_remaining = 0;
                            }
#endif
                            /* Read the file data into memory from the old
                             * volume on a block by block basis. */
                            while ((file_length_remaining > 0) && (ret == FFS_ERR_OK))
                            {
                                /* Determine the size of the next file data
                                 * write, based on the file size and the
                                 * position of the next contiguous flash sector
                                 * break. */
                                ULONG next_file_data_write_length;
                                ULONG contiguous_bytes;
                                ULONG journal_length_remaining;
                                UBYTE *written_data_p;
                                ULONG checksum_position;
                                ULONG journal_header_length;    /* Byte length of
                                                                 * chosen journal header */
                                ULONG write_pos;

                                ffs_SetFFSVolumeBaseFlashSector(new_base_flash_sector);
                                contiguous_bytes = ffs_GetBytesToNextSectorWrap(ffs_GetJournalWritePosition());

                                /* Check if we need some padding */
                                if (contiguous_bytes < smallest_compact_file_data)
                                {
                                    if (contiguous_bytes == 1)
                                    {
                                        journal.journal_type = (UBYTE)FFS_JTYPE_PADDING_1BYTE;
                                        ret = ffs_WriteJournal(&journal, 0);
                                    }
                                    else
                                    {
                                        journal.journal_type = (UBYTE)FFS_JTYPE_PADDING_MULTIBYTE;
                                        journal.padding_multibyte.length = (UBYTE)(contiguous_bytes - 2);
                                        ret = ffs_WriteJournal(&journal, 0);
                                    }

                                    /* Stop write upon error. */
                                    if (ret != FFS_ERR_OK)
                                    {
                                        break;
                                    }

                                    /* Continue on with the next write operation. */
                                    continue;
                                }

                                /* Make a predicted guess about which data journal
                                 * to use (choice may change later based on
                                 * non-contiguous sector addresses. */
                                if (file_length_remaining <= FFS_MAX_COMPACT_FILE_DATA_LENGTH)
                                {
                                    journal_header_length = FFS_BARE_SIZEOF_COMPACT_FILE_DATA_HEADER;
                                }
                                else
                                {
                                    journal_header_length = FFS_BARE_SIZEOF_FILE_DATA_HEADER;
                                }

                                /* Can this flash sector accommodate the
                                 * data remaining to be written (+ journal header)? */
                                if (contiguous_bytes >= file_length_remaining + journal_header_length)
                                {
                                    next_file_data_write_length = file_length_remaining;
                                }
                                else
                                {
                                    /* Check if we need to switch to the
                                     * compact file data journal. */
                                    if (contiguous_bytes <= journal_header_length)
                                    {
                                        journal_header_length = FFS_BARE_SIZEOF_COMPACT_FILE_DATA_HEADER;
                                    }

                                    /* We must shorten the write because of a
                                     * non-contiguous sector address. */
                                    next_file_data_write_length = contiguous_bytes - journal_header_length;

                                    /* Need to switch from file data to
                                     * compact file data? */
                                    if ((journal_header_length == (ULONG)FFS_BARE_SIZEOF_FILE_DATA_HEADER)
                                        && (next_file_data_write_length <= FFS_MAX_COMPACT_FILE_DATA_LENGTH)
                                        && ((contiguous_bytes - FFS_BARE_SIZEOF_COMPACT_FILE_DATA_HEADER) <= FFS_MAX_COMPACT_FILE_DATA_LENGTH))
                                    {
                                        journal_header_length = FFS_BARE_SIZEOF_COMPACT_FILE_DATA_HEADER;
                                        next_file_data_write_length = contiguous_bytes - journal_header_length;
                                    }
                                }

                                /* Limit a single write to 64Kb maximum */
                                if (next_file_data_write_length > FFS_MAX_FILE_DATA_LENGTH)
                                {
                                    next_file_data_write_length = FFS_MAX_FILE_DATA_LENGTH;
                                }

                                /* Prepare the journal for writing. */
                                if (journal_header_length == (ULONG)FFS_BARE_SIZEOF_FILE_DATA_HEADER)
                                {
                                    journal.journal_type = (UBYTE)FFS_JTYPE_FILE_DATA;
                                    /* Not set until entire journal is written */
									journal.file_data.checksum		= FFS_INVALID_CHECKSUM;
                                    journal.file_data.file_id = file_journal->file.file_id;
                                    journal.file_data.offset = this_offset;
                                    journal.file_data.data_length = (USHORT)next_file_data_write_length;

                                    /* Remember where to write the checksum byte after all writes */
                                    checksum_position = ffs_GetJournalWritePosition() + ((UBYTE*)&journal.file_data.checksum - (UBYTE*)&journal.file_data);
                                }
                                else
                                {
                                    journal.journal_type = (UBYTE)FFS_JTYPE_COMPACT_FILE_DATA;
                                    /* Not set until entire journal is written */
									journal.compact_file_data.checksum			= FFS_INVALID_CHECKSUM;
                                    journal.compact_file_data.relative_offset = 0;
                                    journal.compact_file_data.data_length = (UBYTE)next_file_data_write_length;

                                    /* Remember where to write the checksum byte after all writes */
                                    checksum_position = ffs_GetJournalWritePosition() + ((UBYTE*)&journal.file_data.checksum - (UBYTE*)&journal.file_data);
                                }

                                ret = ffs_WriteJournal(&journal, 0);
                                if (ret != FFS_ERR_OK)
                                {
                                    break;
                                }

                                /* Store a pointer to the flash memory address
                                 * where the data payload is about to be written.
                                 * This is used by the checksum calculation
                                 * later on, after all data is written. */
                                written_data_p = ffs_MapVolumePositionToAddress(ffs_GetJournalWritePosition());

                                /* Append the file data to this journal using
                                 * as many read/write cycles as needed. */
                                journal_length_remaining = next_file_data_write_length;
                                while (journal_length_remaining > 0)
                                {
                                    if (journal_length_remaining < buffer_length)
                                    {
                                        this_length = journal_length_remaining;
                                    }
                                    else
                                    {
                                        this_length = buffer_length;
                                    }

                                    /* Read in the next block of data from old journal.
                                     * Note: Corrupt file reads are allowed. */
                                    ffs_SetFFSVolumeBaseFlashSector(old_base_flash_sector);
                                    ret = ffs_ReadFile(file_journal->file.file_id, this_offset, buffer, this_length);

                                    /*CQ980867*/

                                    /* It is observed that call to ffs_ReadFile(…) returns FFS_ERR_END_OF_FILE. 
                                       This seems to be an edge case where in FileJournal written properly and
                                       while writing the corresponding FileDatajournal require consolidation. 
                                       In this case when ReadCache is enabled it is returning FFS_ERR_END_OF_FILE 
                                       and consolidation was failing. The following check is been added
                                       to handle this scenario.*/ 
#ifdef FFS_READ_CACHE_ENABLE                                    
                                    if ((ret != FFS_ERR_OK) && (ret != FFS_ERR_FILE) && (ret != FFS_ERR_END_OF_FILE))
#else                                    
                                    if ((ret != FFS_ERR_OK) && (ret != FFS_ERR_FILE))
#endif                                    
                                    {
                                        break;
                                    }
                                    if (ret == FFS_ERR_FILE)
                                    {
                                        file_is_corrupt = TRUE;
                                    }


                                    /* Write to end of new journal */
                                    ffs_SetFFSVolumeBaseFlashSector(new_base_flash_sector);
                                    ret = ffs_WriteAppendData(buffer, this_length);
                                    if (ret != FFS_ERR_OK)
                                    {
                                        break;
                                    }


                                    /* Update the offset and remaining byte count */
                                    this_offset += this_length;
                                    journal_length_remaining -= this_length;
                                }

                                if (ret == FFS_ERR_OK)
                                {
#ifdef FFS_CRC_ENABLED
                                    ULONG checksum;
#else
                                    UBYTE checksum;
#endif /* FFS_CRC_ENABLED */
                                    ULONG check_length;

                                    /* Calculate and write the checksum byte */
                                    if (journal_header_length == (ULONG)FFS_BARE_SIZEOF_FILE_DATA_HEADER)
                                    {
                                        check_length = ((UBYTE*)&journal.file_data.data[0] - (UBYTE*)&journal.file_data.file_id);

                                        /* File data journal */
                                        checksum = ffs_CalcChecksum(&journal.file_data.file_id,
                                                                    check_length,
                                                                    written_data_p,
                                                                    journal.file_data.data_length);
                                    }
                                    else
                                    {
                                        check_length = ((UBYTE*)&journal.compact_file_data.data[0] - (UBYTE*)&journal.compact_file_data.relative_offset);

                                        /* Compact file data journal */
                                        checksum = ffs_CalcChecksum(&journal.compact_file_data.relative_offset,
                                                                    check_length,
                                                                    written_data_p,
                                                                    journal.compact_file_data.data_length);
                                    }

                                    /* If this file has corrupt data then the
                                     * last [compact] file data journal checksum
                                     * is deliberately invalidated.  This ensures
                                     * the same data contents and integrity
                                     * flagging before and after the consolidation
                                     * process. */
                                    if (file_is_corrupt == TRUE)
                                    {
                                        if (file_length_remaining == next_file_data_write_length)
                                        {
                                            checksum = FFS_INVALID_CHECKSUM;
                                        }
                                    }

                                    /* Write checksum byte with MSB=0 for write verified */
                                    ret = ffs_WriteAbsData(checksum_position, &checksum, sizeof(checksum));
                                }

                                /* CQ79113
                                 * Ensure the next journal position is aligned
                                 * in flash by advancing the write position to
                                 * the next boundary. */
                                write_pos = ffs_GetJournalWritePosition();
                                if ((write_pos % FFS_DATA_ALIGNMENT) != 0)
                                {
                                    write_pos += FFS_DATA_ALIGNMENT - (write_pos % FFS_DATA_ALIGNMENT);

                                    ffs_SetJournalWritePosition(write_pos);
                                }

                                file_length_remaining -= next_file_data_write_length;
                            }
                        }
                        else
                        {
#ifdef FFS_MORE_DEBUGS
                            FFS_LOG(("%d ffscnsl.c : ffs_Consolidate : SUSPICIOUS !!! write failed, ret %d", __LINE__, ret));
#endif
                            /* Write error */
                            break;
                        }

                        if (ret == FFS_ERR_OK)
                        {
                            /* Before resuming consolidation on the next file
                             * the journal read position must be restored to
                             * just after the old file journal. */
                            ffs_SetFFSVolumeBaseFlashSector(old_base_flash_sector);
                            ffs_SetJournalReadPosition(last_journal_read_position);
                        }
                    }

                    if (ret == FFS_ERR_OK)
                    {
                        file_journal = ffs_ReadJournal(FALSE);
                    }
                }


                /* Volume finalisation */

                if (ret == FFS_ERR_OK)
                {
                    /* Write the final consolidation position and validated byte
                     * into the new volume journal. */
                    ffs_SetFFSVolumeBaseFlashSector(new_base_flash_sector);
                    new_volume.consolidation_position = ffs_GetJournalWritePosition();

#ifdef FFS_MORE_DEBUGS
                    FFS_LOG(("%d ffscnsl.c : ffs_Consolidate : New_base_ix %02d, Jour_Write_Pos %05d",
                            __LINE__, new_base_flash_sector, ffs_GetJournalWritePosition()));
#endif                                        
                    new_volume.validated = 0x00;
                    ret = ffs_WriteAbsData(FFS_GET_STRUCT_MEMBER_OFFSET(&new_volume, &new_volume.consolidation_position),
                                           &new_volume.consolidation_position,
                                           sizeof(new_volume.consolidation_position));
                    if (ret == FFS_ERR_OK)
                    {
                        ret = ffs_WriteAbsData(FFS_GET_STRUCT_MEMBER_OFFSET(&new_volume, &new_volume.validated),
                                               &new_volume.validated,
                                               sizeof(new_volume.validated));
                        if (ret == FFS_ERR_OK)
                        {
                            ULONG bytes_to_next_sector;
                            ULONG position;
                            ULONG authorisation;
                            HDI_STATUS status;
                            void *address;

                            /* Erase the flash sectors covering the old volume */
                            status = HDIGetFlashAuthorisation(&authorisation);

#ifdef FFS_MORE_DEBUGS
                            FFS_LOG(("ffscnsl.c : ffs_Consolidate : HDIGetFlashAuthorisation() returned status=%d", status));
#endif
                            position = ffs_GetJournalWritePosition();
                            bytes_to_next_sector = ffs_GetBytesToNextSector(position);

#ifdef FFS_MORE_DEBUGS
                            FFS_LOG(("%d ffscnsl.c : ffs_Consolidate : Jour_Write_Pos %05d, bytes_2_next_sec %05d", 
                              __LINE__, ffs_GetJournalWritePosition(), bytes_to_next_sector));
#endif                            
                            do
                            {
                                /* Get the position of the next flash sector */
                                position += bytes_to_next_sector;
                                address = ffs_MapVolumePositionToAddress(position);
#ifdef FFS_MORE_DEBUGS
                                sector_Ix = ffs_MapVolumePositionToRemappedIndex(position);
#endif
                                
                                if (address == 0)
                                {
                                    break;
                                }
#ifdef FFS_MORE_DEBUGS
                                FFS_LOG(("%d ffscnsl.c : ffs_Consolidate : Erase-Position %05d, bytes_2_next_sec %05d, Sec_Ix %d, Address 0x%08X",
                                  __LINE__, position, bytes_to_next_sector, sector_Ix, address));
#endif

                                /* Erase the sector */
                                status = HDIEraseSector(address, authorisation);
                                
#ifdef FFS_MORE_DEBUGS
                                {   
                                    temp_ptr = (UBYTE *)address;
                                    
                                    for(temp_i = 0; temp_i < bytes_to_next_sector; ++temp_i)
                                    {
                                        if(temp_ptr[temp_i] != 0xFF)
                                        {
                                            FFS_LOG(("%d ffscnsl.c : ffs_Consolidate : SUSPICIOUS !!! Ix %d, 0x%2X", __LINE__, temp_i, temp_ptr[temp_i]));
                                        }
                                    }
                                }
#endif                                
                                if (status != OK)
                                {
#ifdef FFS_MORE_DEBUGS
                                    FFS_LOG(("%d ffscnsl.c : ffs_Consolidate : SUSPICIOUS !!! Erase Failed, status %d", __LINE__, status));
#endif                                    
                                    ffs_SetFlashDeviceFailureFlag();
                                }

#ifdef FFS_TIF_DEBUG
                                ffstif_NotifyErase(ffs_MapVolumePositionToAddress(position),
                                                   ffs_GetSectorSize(ffs_MapVolumePositionToAddress(position)));
#endif
                                bytes_to_next_sector = ffs_GetBytesToNextSector(position);
                            } while (bytes_to_next_sector > 0);

/* Clear the content of active_files_list in RAM. Because a new list going to be build in ffs_ParseVolume() */
#ifdef FFS_READ_CACHE_ENABLE
                            ffs_FlushActiveList();
#endif/*FFS_READ_CACHE_ENABLE*/

                            /* Parse the volume to bring all states up to date */
                            /* IS THIS NECESSARY - CAN'T WE DO IT WHILE CONSOLIDATING */
                            ret = ffs_ParseVolume();
                            FFS_LOG(("ffs_Consolidate() Finished"));
                        }
                    }
                }
            }
            else
            {
#ifdef FFS_MORE_DEBUGS
                FFS_LOG(("%d ffscnsl.c : ffs_Consolidate : SUSPICIOUS !!! write failed, ret %d", __LINE__, ret));
#endif
                ret = FFS_ERR_FLASH_FAILED;
            }
        }
        else
        {
            ret = FFS_ERR_NOT_REQUIRED;
        }

        ffs_ReleaseWorkingBuffer(buffer);
    }

    FFS_APIEXIT(("ffs_Consolidate ret=%d", ret));

#ifdef FFS_MORE_DEBUGS
    FFS_LOG(("ffscnsl.c : ffs_Consolidate : ret=%d ", ret));
#endif

    /* Format Flash in case of consolidation failure */
    if (FFS_ERR_FLASH_FAILED == ret)
    {
        ret = ffs_Format();
    }
#endif /*FFS_USED */

    return ret;
}

#ifdef FFS_MORE_DEBUGS

/****************************************************************************
 *  Function Name : ffs_PrintConsolidationRequirements
 *  Description   : Printing the consolidation requirement
 *
 *  Arguments In  :
 *  Modifies          : File scope consolidation counters.
 *  Returns           :
 ******************************************************************************/
void ffs_PrintConsolidationRequirements(void)
{
    FFS_LOG(("ffscnsl.c : ffs_PrintConsolidationRequirements : fcr : %d fcs %d fccs %d ",
          f_consolidation_requirements,f_consolidation_sectors,f_consolidation_current_size_of_reserved_sectors ));
}
#endif

/****************************************************************************
 *  Function Name : ffs_ResetConsolidationRequirements
 *  Description   : Resets the consolidation requirements to 0 bytes.
 *                  This function is called just before a parsing of the
 *                  journals which accumulates the consolidation requirements.
 *
 *  Arguments In  :
 *  Modifies          : File scope consolidation counters.
 *  Returns           :
 ******************************************************************************/
void ffs_ResetConsolidationRequirements(void)
{
    f_consolidation_requirements = 0;
    f_consolidation_sectors = 0;
    f_consolidation_current_size_of_reserved_sectors = 0;

    /* Overhead is the safety margin required due to non-contiguous
     * flash sector addresses. */
    ffs_AddConsolidationRequirement(f_overhead_bytes);
}


/****************************************************************************
 *
 *  Function Name : f_CheckSpace
 *  Description   : Checks if the requested space is available in both the
 *                  journal and consolidation areas.
 *                  No consolidation is made.
 *
 *  Arguments In  : journal_length          Number of bytes in the journal
 *                                          area.
 *                  consolidation_length    Number of bytes in the
 *                                          consolidation area.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_OUT_OF_SPACE - Absolutely no space.
 *                  FFS_ERR_END_OF_FILE  - No space currently available, but
 *                                         a consolidation may make room.
 *
 ******************************************************************************/
FFS_ERROR f_CheckSpace(ULONG journal_length, ULONG consolidation_length)
{
    FFS_ERROR ret = FFS_ERR_OK;
    ULONG  next_available_sector_size        = 0;
    ULONG  total_next_available_sector_size  = 0;
    ULONG  free_consolidation_requirement    = 0;
    ULONG reserved_consolidation = f_consolidation_current_size_of_reserved_sectors;
    USHORT which_sector          = (USHORT)FFS_GET_NEXT_RESERVED_SECTOR_SIZE;

    /* Check for consolidation space requirements? */
    if (consolidation_length > 0)
    {
        /* Too big for reserved sectors? */
        if ((f_consolidation_requirements + consolidation_length) > reserved_consolidation)
        {
            free_consolidation_requirement  = reserved_consolidation - f_consolidation_requirements;
            /* Can we reserve another sector? */
            total_next_available_sector_size = next_available_sector_size = f_GetSizeOfReservedConsolidationSector(which_sector);

            while ((next_available_sector_size > 0) &&
                    (consolidation_length > (total_next_available_sector_size + free_consolidation_requirement)))
            {
                next_available_sector_size        = f_GetSizeOfReservedConsolidationSectorEx(++which_sector);
                total_next_available_sector_size += next_available_sector_size;
            }
            /* If we can reserve sector size as per passed consolidation length */
            if ((total_next_available_sector_size + free_consolidation_requirement) >= consolidation_length)
            {
                reserved_consolidation += total_next_available_sector_size;
                /* Does this new sector overlap the journaling area? */
                if ((ffs_GetJournalWritePosition() + consolidation_length)
                        >= (ffs_GetFFSVolumeSize() - reserved_consolidation))
                {
                   /* 
                    * if current write pos + consolidation length 
                    * goes beyond vol_size - reserved consolidation,
                    * then return eof, so that it will trigger consolidation
                    */
                    ret = FFS_ERR_END_OF_FILE;
                }
            }
            else
            {
                /* There is no available sector for the consolidation area to
                 * grow into. */
                ret = FFS_ERR_OUT_OF_SPACE;
            }
        }
    }

    /* Check for journal space requirements? */
    if ((ret == FFS_ERR_OK) && ((journal_length > 0) && (consolidation_length == 0)))
    {
        if ((ffs_GetJournalWritePosition() + journal_length)
                >= (ffs_GetFFSVolumeSize() - reserved_consolidation))
        {
            ret = FFS_ERR_END_OF_FILE;
        }
    }

    return ret;
}

/****************************************************************************
 *
 *  Function Name : ffs_CheckSpace
 *  Description   : Checks if the requested space is available in both the
 *                  journal and consolidation areas.
 *                  This call is only to be called when the space is really
 *                  needed because the function will perform a consolidation
 *                  process to try and satisfy the request.
 *                  Called when a new journal is being written.
 *
 *  Arguments In  : journal_length          Number of bytes in the journal
 *                                          area.
 *                  consolidation_length    Number of bytes in the
 *                                          consolidation area.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_OK_CONSOLIDATED - Space was found, but
 *                                            consolidation had to be performed
 *                                            so caller beware.
 *                  FFS_ERR_OUT_OF_SPACE    - No space for new consolidation
 *                                            req. and/or new journal space.
 *
 ******************************************************************************/
FFS_ERROR ffs_CheckSpace(ULONG journal_length, ULONG consolidation_length)
{
    FFS_ERROR ret;

    ret = f_CheckSpace(journal_length, consolidation_length);

    /* Should we attempt a consolidation? */
    if (ret == FFS_ERR_END_OF_FILE||ret==FFS_ERR_OUT_OF_SPACE)
    {

#ifdef FFS_MORE_DEBUGS
        FFS_LOG(("%d ffscnsl.c ffs_CheckSpace : ffs_Consolidate triggered : printing consolidation requirements ret : 0x%x ",__LINE__, ret));
        ffs_PrintConsolidationRequirements();
#endif
        
        ret = ffs_Consolidate(FALSE);
        if (ret == FFS_ERR_OK)
        {
            /* Try again now after consolidation */
            ret = f_CheckSpace(journal_length, consolidation_length);
            if (ret == FFS_ERR_OK)
            {
                /* Special retrun to show that space is available, but a
                 * consolidation process was run to achieve the space.
                 * This flag is needed so the caller can re-evaluate the
                 * write operation which may have been based on previous
                 * sector wrap positions or previous journals (such as the
                 * conditions a compact file data journal needs). */
                ret = FFS_ERR_OK_CONSOLIDATED;
            }
            else if (ret == FFS_ERR_END_OF_FILE)
            {
                ret = FFS_ERR_OUT_OF_SPACE;
            }
        }
    }

    return ret;
}

/****************************************************************************
 *
 *  Function Name : ffs_AddConsolidationRequirement
 *  Description   : Adds a new consolidation requirement.  The total
 *                  requirement is built up from several calls to this
 *                  function as the journal area is parsed.
 *                  It is assumed that a check for space has previously been
 *                  made.
 *
 *  Arguments In  : length      The byte length to add.
 *
 *  Modifies      : f_consolidation_requirements file scope variable.
 *
 *  Returns       :
 *
 ******************************************************************************/
void ffs_AddConsolidationRequirement(ULONG length)
{
    f_consolidation_requirements += length;

    /* Does the number of reserved sectors for consolidation need to grow? */
    while (f_consolidation_requirements > f_consolidation_current_size_of_reserved_sectors)
    {
        /* Add the size of the sector to the reserved byte count */
        f_consolidation_current_size_of_reserved_sectors += f_GetSizeOfReservedConsolidationSector(FFS_GET_NEXT_RESERVED_SECTOR_SIZE);

        /* Increment the number of reserved sectors. */
        f_consolidation_sectors++;

#ifdef FFS_MORE_DEBUGS
        FFS_LOG((" ffscnsl.c ffs_AddConsolidationRequirement : Moving to next sector : f_consolidation_sectors : %d f_consolidation_current_size_of_reserved_sectors : %d ",
                   f_consolidation_sectors, f_consolidation_current_size_of_reserved_sectors));
#endif        

#ifdef FFS_TIF_DEBUG
        {
            FLASH_FILE_DESCP *flash_descp_p = ffs_GetFlashDescriptor();
            int sector_index = (ffs_GetFFSVolumeBaseFlashSector() + flash_descp_p->sectors - f_consolidation_sectors) % flash_descp_p->sectors;
            void *address = flash_descp_p->sector_table_p[sector_index].start_sector;
            ffstif_NotifyReservedSector(address, TRUE);
        }
#endif /* FFS_TIF_DEBUG */
    }
}

/****************************************************************************
 *
 *  Function Name : ffs_SubstractConsolidationRequirement
 *  Description   : Substracts a new consolidation requirement when 
 *                  we delete a file
 *
 *  Arguments In  : length      The byte length to substract.
 *
 *  Modifies      : f_consolidation_requirements file scope variable.
 *
 *  Returns       :
 *
 ******************************************************************************/

/* ULive01295880 */
void ffs_SubstractConsolidationRequirement(ULONG length)
{
    ULONG next_reserved_cons_sector_size = 0;

    f_consolidation_requirements -= length;

    if(f_consolidation_sectors > 1 )
    {
        next_reserved_cons_sector_size = f_GetSizeOfReservedConsolidationSector(FFS_GET_CURRENT_RESERVED_SECTOR_SIZE);
        
        while(f_consolidation_requirements < (f_consolidation_current_size_of_reserved_sectors - next_reserved_cons_sector_size))
        {
            /* Add the size of the sector to the reserved byte count */
            f_consolidation_current_size_of_reserved_sectors -= next_reserved_cons_sector_size;

            /* Increment the number of reserved sectors. */
            f_consolidation_sectors--;

#ifdef FFS_MORE_DEBUGS
        FFS_LOG(("ffscnsl.c : ffs_SubstractConsolidationRequirement : Moving to next sector : f_consolidation_sectors : %d f_consolidation_current_size_of_reserved_sectors : %d ",
                  f_consolidation_sectors, f_consolidation_current_size_of_reserved_sectors));
#endif   

        }
    }
    else
    {
        /* Do nothing */
        /* We should always reserve 1 sector for volume journal , even though if we delete all the files
                  our consoildation requirement should be substracted, but f_consolidation_sectors value should 
                  never reach 0, why because always volume journal is occupying 28 bytes in base sector, so we include 
                  these bytes into our consideration and there is no way to delete a volume journal, otherthan erasing that sector.
                  if f_consolidation_sectors becomes 0, in consolidation we will end up trying write the data which has NON-FF data so to
                  avoid that only the above check is added */
    }
    
}


/****************************************************************************
 *
 *  Function Name : f_GetSizeOfReservedConsolidationSector
 *  Description   : Gets the size of the flash sector which would next be
 *                  reserved by the consolidation area.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : The size of the sector.
 *
 ******************************************************************************/
ULONG f_GetSizeOfReservedConsolidationSector(FFS_SECTOR_PLACEMENT which_sector)
{
    FLASH_FILE_DESCP *flash_descr_p;
    USHORT next_sector;
    USHORT physical_sector;
    ULONG size;

    /* The below algorthim will give the size of next sector which has to be reserved OR
       the current sector size which is already reserved.
       This is based on 'which_sector' variable, which_sector = FFS_GET_CURRENT_RESERVED_SECTOR_SIZE 
       will give the size current reserved sector.
       Whereas which_sector=FFS_GET_NEXT_RESERVED_SECTOR_SIZE will give us the size of 
       next available sector to reserve */

    flash_descr_p = ffs_GetFlashDescriptor();

    /* Get the volume sector index we are now reserving */
    next_sector = flash_descr_p->sectors - f_consolidation_sectors - (int)which_sector;

    /* Don't allow all sectors for consolidation */
    if (next_sector == 0)
    {
        size = 0;
    }
    else
    {
        /* Map the volume sector to the physical sector */
        physical_sector = ffs_GetMappedSectorIndex(next_sector);
        size = flash_descr_p->sector_table_p[physical_sector].size_sector;
    }

    return size;
}


/****************************************************************************
 *
 *  Function Name : ffs_CalcConsolidationRequirement
 *  Description   : Calculates the total consolidation requirement for the
 *                  specified file.
 *
 *  Arguments In  : filename        File name.
 *                  file_size       Byte length of the file.
 *
 *  Modifies      :
 *
 *  Returns       : The total number of bytes required to be reserved.
 *
 ******************************************************************************/
ULONG ffs_CalcConsolidationRequirement(const UBYTE *filename,
                                       const ULONG file_size)
{
    ULONG size_remaining = file_size;
    ULONG bytes;
    ULONG journal_size;
    ULONG this_data_length;

    /* Must have the file journal with filename payload, including NULL
     * terminator. */
    bytes = FFS_BARE_SIZEOF_FILE_HEADER + strlen((const char *)filename) + 1;

    /* CQ79113
       Round up to the nearest alignment boundary. */
    if ((bytes % FFS_DATA_ALIGNMENT) != 0)
    {
        bytes += FFS_DATA_ALIGNMENT - (bytes % FFS_DATA_ALIGNMENT);
    }

    /* Generate one or more file data or compact file data journals */
    while (size_remaining > 0)
    {
        /* Cap this journal data size at the 64Kb limit. */
        if (size_remaining > FFS_MAX_FILE_DATA_LENGTH)
        {
            this_data_length = FFS_MAX_FILE_DATA_LENGTH;
        }
        else
        {
            this_data_length = size_remaining;
        }

        /* Does it fit into a compact file data journal? */
        if (this_data_length <= FFS_MAX_COMPACT_FILE_DATA_LENGTH)
        {
            journal_size = (FFS_BARE_SIZEOF_COMPACT_FILE_DATA_HEADER + this_data_length);
        }
        else
        {
            /* Must use a full size file data journal */
            journal_size = (FFS_BARE_SIZEOF_FILE_DATA_HEADER + this_data_length);
        }

        /* CQ79113
           Round up journal sized to the nearest alignment boundary. */
        if ((journal_size % FFS_DATA_ALIGNMENT) != 0)
        {
            journal_size += FFS_DATA_ALIGNMENT - (journal_size % FFS_DATA_ALIGNMENT);
        }

        bytes += journal_size;
        size_remaining -= this_data_length;
    }

    return bytes;
}


/****************************************************************************
 *
 *  Function Name : ffs_GetWorkingBuffer
 *  Description   : Gets a pointer to the working buffer to be used for the
 *                  consolidation read/write buffer and write data
 *                  comparison.
 *
 *                  This buffer is essential to the consolidation process
 *                  and a warrants special mention.  The memory footprint
 *                  of FFS can be reduced by making this buffer smaller.
 *
 *                  The smaller the buffer the longer the consolidation
 *                  process and write data comparison may take.
 *
 *                  Consolidation occurs on a file by file basis.  If the
 *                  buffer is smaller than a file, then the file consolidation
 *                  will take longer as multiple read operations are required.
 *
 *  Arguments In  :
 *
 *  Modifies      : length      Receives the length of the buffer.
 *
 *  Returns       : Pointer to the buffer.
 *
 ******************************************************************************/
UBYTE *ffs_GetWorkingBuffer(USHORT *length)
{
#ifdef FFS_USED /* nazeel added */

    static UBYTE f_buffer[FFS_STATIC_WORKING_BUFFER_SIZE];

    *length = FFS_STATIC_WORKING_BUFFER_SIZE;

    return f_buffer;

#endif  /*FFS_USED*/
}


/****************************************************************************
 *
 *  Function Name : ffs_ReleaseWorkingBuffer
 *  Description   : Releases access to the consolidation buffer returned by a
 *                  call to ffs_GetWorkingBuffer();
 *
 *  Arguments In  : buffer      Pointer to the buffer.
 *
 *  Modifies      :
 *
 *  Returns       : Pointer to the buffer.
 *
 ******************************************************************************/
void ffs_ReleaseWorkingBuffer(UBYTE *buffer)
{
    /* No action */
#ifdef FFS_USED /* nazeel added */
    (void)buffer;   /* For LINT */
#endif  /*FFS_USED*/
}


/****************************************************************************
 *
 *  Function Name : ffs_SetConsolidationOverhead
 *  Description   : Sets the byte length of the consolidation overhead.
 *                  The overhead is calculated from the number of
 *                  non-contiguous flash sector addresses.  The overhead is
 *                  always added to the consolidation requirements.
 *
 *  Arguments In  : overhead_bytes  The number of bytes that must be added
 *                                  to the consolidation requirements of
 *                                  new volumes.
 *
 *  Modifies      : f_overhead_bytes file scope variable.
 *
 *  Returns       :
 *
 ******************************************************************************/
void ffs_SetConsolidationOverhead(ULONG overhead_bytes)
{
    f_overhead_bytes = overhead_bytes;

    FFS_LOG(("ffs_SetConsolidationOverhead() is %d bytes", overhead_bytes));
}


/****************************************************************************
 *
 *  Function Name : ffs_GetConsolidationOverhead
 *  Description   : Gets the consolidation overhead previously set with a call
 *                  to ffs_SetConsolidationOverhead().
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : The number of bytes set for the consolidation overhead.
 *
 ******************************************************************************/
ULONG ffs_GetConsolidationOverhead(void)
{
    return f_overhead_bytes;
}


/****************************************************************************
 *
 *  Function Name : ffs_GetReservedConsolidationPositionStart
 *  Description   : Gets the start position of the consolidation area.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : The volume position of the consolidation area.
 *
 ******************************************************************************/
ULONG ffs_GetReservedConsolidationPositionStart(void)
{
    return ffs_GetFFSVolumeSize() - f_consolidation_current_size_of_reserved_sectors;
}


/****************************************************************************
 *
 *  Function Name : ffs_ConsolidationPerformedFlag
 *  Description   : Gets the BOOLEAN flag indicating if a consolidation process
 *                  has been performed.  The flag can be reset to FALSE
 *                  by a call to ffs_ResetConsolidationPerformedFlag().
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : TRUE if a consolidation has occured since the last
 *                  time the flag has been reset.
 *                  FALSE if no consolidation ahs occured.
 *
 ******************************************************************************/
BOOLEAN ffs_ConsolidationPerformedFlag(void)
{
    return f_consolidation_performed_flag;
}


/****************************************************************************
 *
 *  Function Name : ffs_ResetConsolidationPerformedFlag
 *  Description   : Resets the flag to FALSE so it be later tested by a call
 *                  to ffs_ConsolidationPerformedFlag().
 *
 *  Arguments In  :
 *
 *  Modifies      : f_consolidation_performed_flag file scope variable
 *
 *  Returns       :
 *
 ******************************************************************************/
void ffs_ResetConsolidationPerformedFlag(void)
{
    f_consolidation_performed_flag = FALSE;
}

/****************************************************************************
 *
 *  Function Name : ffs_GetConsolidatedSectorsCount
 *  Description   : to find the consolidated sectors count.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : number of consolidated sectors.
 *
 ******************************************************************************/
USHORT ffs_GetConsolidatedSectorsCount(void)
{
	return f_consolidation_sectors;
}

/****************************************************************************
 *
 *  Function Name : ffs_GetConsolidationReservedSectors
 *  Description   : to find the size of the consolidated reserved sectors.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : size of the consolidated reserved sectors.
 *
 ******************************************************************************/
ULONG ffs_GetConsolidationReservedSectors(void)
{
	return f_consolidation_current_size_of_reserved_sectors;
}

/****************************************************************************
 *
 *  Function Name : f_GetSizeOfReservedConsolidationSectorEx
 *  Description   : to find the size of the specified consolidated reserved sector.
 *
 *  Arguments In  : which_sector
 *
 *  Modifies      :
 *
 *  Returns       : size of the consolidated reserved sector.
 *
 ******************************************************************************/
static ULONG f_GetSizeOfReservedConsolidationSectorEx(USHORT which_sector)
{
    FLASH_FILE_DESCP *flash_descr_p;
    USHORT next_sector;
    USHORT physical_sector;
    ULONG size;

    flash_descr_p = ffs_GetFlashDescriptor();
    /* Get the volume sector index we are now reserving */
    next_sector = flash_descr_p->sectors - f_consolidation_sectors - which_sector;

    /* Don't allow all sectors for consolidation */
    if (next_sector == 0)
    {
        size = 0;
    }
    else
    {
        /* Map the volume sector to the physical sector */
        physical_sector = ffs_GetMappedSectorIndex(next_sector);
        size            = flash_descr_p->sector_table_p[physical_sector].size_sector;
    }

    return size;
}


#endif /* FFS_USED*/

