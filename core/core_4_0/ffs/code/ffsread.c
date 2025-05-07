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
*  File Name           :  ffsread.c
*  Author              :  Luc Kennedy-Lamb
*  Originated          :  12/08/2005
*
*  Description         :  FFS reading functions.
*                      :
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
* $Revision:   1.0  $$Author:   prakashk  $$Date:   Nov 02 2006 12:35:32  $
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
#include "ffs_cfg.h"
#include "ffsramls.h"


/******************************************
 *
 * Constants
 *
 ******************************************/

#define FFS_UNKNOWN_JOURNAL_TYPE_LENGTH     0xFFFFFFFF


/******************************************
 *
 * Global Variables
 *
 ******************************************/
/* The no of bytes read from a file */

ULONG file_data_read;
/******************************************
 *
 * Local Variables
 *
 ******************************************/

/* The file_id of the last read journal */
static USHORT f_last_read_file_id;

/* The file data offset of the last read */
static ULONG f_last_read_data_offset;


/******************************************
 *
 * Local Functions
 *
 ******************************************/

static ULONG f_GetMinJournalLength(FFS_JOURNAL *header);
static void f_ScanForNextJournal(ULONG *read_pos);



/****************************************************************************
 *
 *  Function Name : ffs_ReadJournal
 *  Description   : Reads a journal from the FFS volume.
 *                  The journal read position is advanced automatically
 *                  when this function returns.
 *
 *  Arguments In  : first       If TRUE the first journal entry is returned.
 *                              If FALSE the next journal entry is returned.
 *
 *  Modifies      :
 *
 *  Returns       : Pointer to journal in flash memory.
 *                  NULL if there are no more journals.
 *
 ******************************************************************************/
FFS_JOURNAL *ffs_ReadJournal(BOOLEAN first)
{
    FFS_JOURNAL *header;
    ULONG read_pos;
    ULONG length;
    BOOLEAN skipped_corrupt_journal;
    BOOLEAN corrupt_length;
    ULONG reserved_consolidation_position_start;
    LONG temp_offset;

    /*FFS_APIENTER(("ffs_ReadJournal"));*/

    if (first == TRUE)
    {
        /* Rewind read position to first journal */
        ffs_SetJournalReadPosition(0);
    }

    /* Get current position */
    read_pos = ffs_GetJournalReadPosition();

    /* Cache the start position of the consolidation area to ensure we don't
     * read into it. */
    reserved_consolidation_position_start = ffs_GetReservedConsolidationPositionStart();

    /* Loop until a valid journal is found or no more journals exist. */
    do
    {
        skipped_corrupt_journal = FALSE;

        /* Never read into the reserved consolidation area */
        if (read_pos >= reserved_consolidation_position_start)
        {
            header = 0;
            break;
        }

        /* Get a physical address for this position */
        header = (FFS_JOURNAL*)ffs_MapVolumePositionToAddress(read_pos);

        /* Check this read position is valid. */
        if (header == 0)
        {
            break;
        }


#ifdef FFS_DEBUG   /* Temporary debug code for data alignment testing. */
        if (((read_pos % FFS_DATA_ALIGNMENT) != 0)
            && (header->journal_type != (UBYTE)FFS_JTYPE_PADDING_1BYTE)
            && (header->journal_type != (UBYTE)FFS_JTYPE_PADDING_MULTIBYTE))
        {
            FFS_LOG(("ffs_ReadJournal() detected unaligned journal in flash (offset %d)", read_pos));
        }
#endif

        /* Check this read position is not too close to a non-contiguous
         * sector boundary. */
        if (ffs_GetBytesToNextSectorWrap(read_pos) < f_GetMinJournalLength(header))
        {
            header = 0;
            break;
        }

        /* Determine the overall length of this journal */
        length = ffs_GetJournalLength(header);

        /* End of journal area */
        if (length == 0)
        {
            header = 0;
            break;
        }

        /* Unknown journal? */
        if (length == FFS_UNKNOWN_JOURNAL_TYPE_LENGTH)
        {
            /* Scan forward byte by byte until a verifiable journal is found. */
            read_pos += FFS_DATA_ALIGNMENT;
            f_ScanForNextJournal(&read_pos);
            skipped_corrupt_journal = TRUE;
            continue;
        }

        /* Check for corrupt journals.  This happens when a power failure
         * occurs during the writing of the journal header for the types
         * File, Deleted File, File Data and Compact File Data journals. */
        corrupt_length = FALSE;
        switch (header->journal_type)
        {
        case FFS_JTYPE_FILE:
            /* If the checksum does not verify, skip this file. */
            if (ffs_VerifyChecksum(header) == FALSE)
            {
                corrupt_length = TRUE;
                skipped_corrupt_journal = TRUE;
                break;
            }
            /* Fall through to data_length verification for delete files
             * as they are the same structure. */

        case FFS_JTYPE_DELETED_FILE:
            if (header->file.filename_length == 0xFFFF)
            {
                corrupt_length = TRUE;
                length = FFS_BARE_SIZEOF_FILE_HEADER;
                skipped_corrupt_journal = TRUE;
            }

            /* Remember the last read file_id, used for compact file data
             * journals following this file journal. */
            f_last_read_file_id = header->file.file_id;
            f_last_read_data_offset = 0;
            break;

        case FFS_JTYPE_FILE_DATA:
            if (ffs_VerifyChecksum(header) == FALSE)
            {
                corrupt_length = TRUE;
                length = FFS_BARE_SIZEOF_FILE_HEADER;
                skipped_corrupt_journal = TRUE;
            }

            /* Remember the last read file_id, used for compact file data
             * journals following this file data journal. */
            f_last_read_file_id = header->file_data.file_id;
            f_last_read_data_offset = header->file_data.offset + header->file_data.data_length;
            break;

        case FFS_JTYPE_COMPACT_FILE_DATA:
            if (ffs_VerifyChecksum(header) == FALSE)
            {
                corrupt_length = TRUE;
                length = FFS_BARE_SIZEOF_COMPACT_FILE_DATA_HEADER;
                skipped_corrupt_journal = TRUE;
            }
            if (header->compact_file_data.relative_offset >= 0)
            {
                temp_offset = (LONG)header->compact_file_data.relative_offset;
                f_last_read_data_offset += (ULONG)temp_offset;
            }
            else
            {
                /* To avoid LINT warnings on the variable types, a temporary
                 * is used and a negative is made a positive before the
                 * subtraction. */
                temp_offset = (LONG)(header->compact_file_data.relative_offset * -1);
                f_last_read_data_offset -= (ULONG)temp_offset;
            }
            f_last_read_data_offset += header->compact_file_data.data_length;
            break;

        default:
            break;   /* Never happens */
        }


        if (corrupt_length == TRUE)
        {
            /* Scan forward until a verifiable journal is found. */
            read_pos += FFS_DATA_ALIGNMENT;
            f_ScanForNextJournal(&read_pos);
            ffs_SetJournalReadPosition(read_pos);
            skipped_corrupt_journal = TRUE;
            continue;
        }


        /* Advance the read position to the next journal */
        read_pos += length;

        /* CQ79113
         * Ensure the next journal position is aligned in flash by
         * increasing the read position to next alignment boundary. */
        if ((read_pos % FFS_DATA_ALIGNMENT) != 0)
        {
            read_pos += FFS_DATA_ALIGNMENT - (read_pos % FFS_DATA_ALIGNMENT);
        }

        ffs_SetJournalReadPosition(read_pos);

    } while (skipped_corrupt_journal == TRUE);

    /*FFS_APIEXIT(("ffs_ReadJournal", (ULONG)header));*/

    return header;
}


/****************************************************************************
 *
 *  Function Name : ffs_GetJournalLength
 *  Description   : Determines the byte length of a journal.
 *
 *  Arguments In  : header      Pointer to the journal header structure.
 *
 *  Modifies      :
 *
 *  Returns       : Byte length of the journal.
 *
 ******************************************************************************/
ULONG ffs_GetJournalLength(const FFS_JOURNAL *header)
{
#ifdef FFS_CRC_ENABLED
    static const UBYTE ff_header_comparison[18] = {0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff};
#else
    static const UBYTE ff_header_comparison[6] = {0xff,0xff,0xff,0xff,0xff,0xff};
#endif    
    ULONG length;

    switch (header->journal_type)
    {
    case FFS_JTYPE_DELETED_FILE:
        length = FFS_BARE_SIZEOF_FILE_HEADER + header->file.filename_length;
        break;

    case FFS_JTYPE_VOLUME:
        length = FFS_BARE_SIZEOF_VOLUME_HEADER;
        break;

    case FFS_JTYPE_FILE_DATA:
        length = FFS_BARE_SIZEOF_FILE_DATA_HEADER
                 + header->file_data.data_length;
        break;

    case FFS_JTYPE_COMPACT_FILE_DATA:
        length = FFS_BARE_SIZEOF_COMPACT_FILE_DATA_HEADER
                 + header->compact_file_data.data_length;
        break;

    case FFS_JTYPE_PADDING_1BYTE:
        length = 1;
        break;

    case FFS_JTYPE_PADDING_MULTIBYTE:
        length = 2 + header->padding_multibyte.length;
        break;

    case FFS_JTYPE_FILE:
        /* Check if this journal really exists as it matches 0xFF!!! */
        if (memcmp(header, ff_header_comparison, sizeof(ff_header_comparison)) != 0)
        {
            length = FFS_BARE_SIZEOF_FILE_HEADER + header->file.filename_length;
        }
        else
        {
            /* End of journal area */
            length = 0;
        }
        break;

    default: /* Unknown journal type!!! */
        length = FFS_UNKNOWN_JOURNAL_TYPE_LENGTH;
        break;
    }

    return length;
}


/****************************************************************************
 *
 *  Function Name : f_GetMinJournalLength
 *  Description   : Returns the minimum length for a journal of the specified
 *                  type.
 *
 *  Arguments In  : header      Pointer to the journal
 *
 *  Modifies      :
 *
 *  Returns       : The minimum byte length for the journal type.
 *
 ******************************************************************************/
ULONG f_GetMinJournalLength(FFS_JOURNAL *header)
{
    ULONG length;

    switch (header->journal_type)
    {
    case FFS_JTYPE_FILE:
    case FFS_JTYPE_DELETED_FILE:
        length = (ULONG)(FFS_BARE_SIZEOF_FILE_HEADER + 2);
        break;

    case FFS_JTYPE_VOLUME:
        length = FFS_BARE_SIZEOF_VOLUME_HEADER;
        break;

    case FFS_JTYPE_FILE_DATA:
        length = (ULONG)(FFS_BARE_SIZEOF_FILE_DATA_HEADER + 1);
        break;

    case FFS_JTYPE_COMPACT_FILE_DATA:
        length = (ULONG)(FFS_BARE_SIZEOF_COMPACT_FILE_DATA_HEADER + 1);
        break;

    case FFS_JTYPE_PADDING_1BYTE:
        length = FFS_BARE_SIZEOF_PADDING_1BYTE_HEADER;
        break;

    case FFS_JTYPE_PADDING_MULTIBYTE:
        length = FFS_BARE_SIZEOF_PADDING_MULTIBYTE_HEADER;
        break;

    default: /* Unknown journal type!!! */
        length = 0;
        break;
    }

    return length;
}


/****************************************************************************
 *
 *  Function Name : f_ScanForNextJournal
 *  Description   : Scans forward for the next journal after a corruption
 *                  has been detected.
 *
 *  Arguments In  : read_pos
 *
 *  Modifies      : read_pos on exit contains the position of the next
 *                  identified journal.
 *
 *  Returns       :
 *
 ******************************************************************************/
void f_ScanForNextJournal(ULONG *read_pos)
{
    /* We try to identify the next verifiable journal by scanning
     * forward for at least 66,000 bytes, looking for a valid
     * journal type and valid checksum.
     * The only journals that can be verified are:
     *      File, File Data and Compact File Data journals. */

    ULONG scan_pos = *read_pos;
    ULONG scan_limit;
    ULONG i;
    ULONG min_journal_length;
    ULONG bytes2sectorwrap;
    ULONG length;
    FFS_JOURNAL *header;
    UBYTE *scan_address;
    BOOLEAN journal_found = FALSE;
#ifdef FFS_READ_CACHE_ENABLE
    FFS_ACTIVE_FILES_RAM_LIST                   file_Info = {0};
    MEMORY_TAG                                           tag_found = NULL;
#endif /*FFS_READ_CACHE_ENABLE*/

    FFS_APIENTER(("f_ScanForNextJournal(read_pos=0x%08x, *read_pos=%d)", read_pos, *read_pos));

    /* Limit the scan to the volume size. */
    scan_limit = ffs_GetFFSVolumeSize() - scan_pos - 1;
    if (scan_limit > (ULONG)(FFS_BARE_SIZEOF_FILE_DATA_HEADER + FFS_MAX_FILE_DATA_LENGTH))
    {
        scan_limit = FFS_BARE_SIZEOF_FILE_DATA_HEADER + FFS_MAX_FILE_DATA_LENGTH;
        scan_limit += FFS_DATA_ALIGNMENT - (scan_limit % FFS_DATA_ALIGNMENT);
    }

    FFS_LOG(("Scanning forward for verifiable journals..."));
    for (i = 0; i < scan_limit; )
    {
        scan_address = (UBYTE*)ffs_MapVolumePositionToAddress(scan_pos + i);
        bytes2sectorwrap = ffs_GetBytesToNextSectorWrap(scan_pos + i);

        for (; bytes2sectorwrap > 0; bytes2sectorwrap-=FFS_DATA_ALIGNMENT, scan_address+=FFS_DATA_ALIGNMENT, i += FFS_DATA_ALIGNMENT)
        {
            /* Get a physical address for this position */
            header = (FFS_JOURNAL*)scan_address;

            /* Only care about verifiable journal types */
            switch (header->journal_type)
            {
                case FFS_JTYPE_FILE_DATA:
                case FFS_JTYPE_COMPACT_FILE_DATA:
                case FFS_JTYPE_FILE:

                    /* Each journal type has a minimum length it can support */
                    min_journal_length = f_GetMinJournalLength(header);

                    /* Is there enough data before the next sector wrap point
                     * to hold the minimum journal length? */
                    bytes2sectorwrap = ffs_GetBytesToNextSectorWrap(scan_pos + i);
                    if (min_journal_length <= bytes2sectorwrap)
                    {
                        /* Get the actual length */
                        length = ffs_GetJournalLength(header);

                        /* Is there enough data before the next sector wrap point
                         * to hold the actual journal length? */
                        if ((length <= bytes2sectorwrap) && (length > 0))
                        {
                            /* Verify the checksum is valid. */
                            if (ffs_VerifyChecksum(header) == TRUE)
                            {
                                /* Set the next journal read position. */
                                *read_pos = scan_pos + i;

                                journal_found = TRUE;

/* CQ 1291189 */
#ifdef FFS_READ_CACHE_ENABLE
                                if((UBYTE)FFS_JTYPE_FILE == header->journal_type)
                                {
                                    if(FFS_ERR_FILE_NOT_FOUND == ffs_FindFileFromActiveList(header->file.file_id, NULL, &file_Info, &tag_found))
                                    {
                                        FFS_LOG(("\n f_ScanForNextJournal : found one active file %s at read pos : %d \n",header->file.filename, *read_pos ));
                                        ffs_AppendFileInActiveList(&header->file, header->file.filename, *read_pos);
                                    }
                                    else
                                    {
                                        FFS_LOG(("\n f_ScanForNextJournal : file %s already added into active file list \n",header->file.filename));
                                    }
                                } 
#endif /*FFS_READ_CACHE_ENABLE*/
                                
                                break;


                            }
                        }
                    }
                    break;

                default:
                    continue;
            }

            if (journal_found == TRUE)
            {
                break;
            }
        }

        if (journal_found == TRUE)
        {
            break;
        }
    }

    /* Was no valid header found? */
    if (journal_found == FALSE)
    {
        FFS_LOG(("Scanning backwards for non-FF byte..."));

        /* Scan backwards to find the first non-FFh byte.
         * This marks the boundary for the next journal
         * write position. */
        i = scan_limit;
        while(i > 0)
        {
            i -= FFS_DATA_ALIGNMENT;
            if (*(UBYTE*)ffs_MapVolumePositionToAddress(scan_pos + i) != 0xFF)
            {
                /* Update the read position. */
                *read_pos = scan_pos + i + FFS_DATA_ALIGNMENT;

                break;
            }
        }
    }

    FFS_APIEXIT(("f_ScanForNextJournal *read_pos=%d", *read_pos));
}


/****************************************************************************
 *
 *  Function Name : ffs_GetLastReadFileID
 *  Description   : Gets the file_id from the last read journal.
 *                  This file_id is used to determine the file owner for
 *                  compact file data journals because they don't contain a
 *                  file_id themselves, they belong to the previous journal's.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : The last read file_id.
 *
 ******************************************************************************/
USHORT ffs_GetLastReadFileID(void)
{
    return f_last_read_file_id;
}


/****************************************************************************
 *
 *  Function Name : ffs_GetLastReadDataOffset
 *  Description   : Gets the data offset for the last read journal.
 *                  This is the offset into the file, not the volume.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : The last data offset position.
 *
 ******************************************************************************/
ULONG ffs_GetLastReadDataOffset(void)
{
    return f_last_read_data_offset;
}


/****************************************************************************
 *
 *  Function Name : ffs_ReadFile
 *  Description   : Reads a block of data from a file.
 *
 *  Arguments In  : file_id         File identifier.
 *                  offset          The byte offset into the file to read from.
 *                  length          The length of the block to read.
 *
 *  Modifies      : data            Receives the file data.
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FILE - Corrupt file.
 *                  FFS_ERR_FILE_NOT_FOUND - File does not exist.
 *                  FFS_ERR_PARAMETER - Invalid parameter passed in.
 *
 ******************************************************************************/
FFS_ERROR ffs_ReadFile(const USHORT file_id, const ULONG offset,
                       UBYTE *data, const ULONG length)
{
    FFS_ERROR ret = FFS_ERR_OK;
    ULONG                       file_size = 0;

#ifdef FFS_READ_CACHE_ENABLE
    FFS_ACTIVE_FILES_RAM_LIST                   file_Info = {0};
    MEMORY_TAG                                           tag_found = NULL;
#endif /*FFS_READ_CACHE_ENABLE*/

    FFS_APIENTER(("ffs_ReadFile(file_id=%d, offset=%u, data=0x%08x, length=%u)", file_id, offset, data, length));

    if ((file_id != 0) && (data != 0) && (length != 0))
    {

#ifdef FFS_READ_CACHE_ENABLE
        /* Will refer only RAM list and returns the information required.Dont access the flash */
        ret = ffs_FindFileFromActiveList(file_id, (UBYTE*)"", &file_Info, &tag_found);
        if((ret == FFS_ERR_OK) && (tag_found != NULL))
        {
            if (file_Info.offset.first_data_journal_offset != FFS_INVALID_FIRST_DATA_JOURNAL_OFFSET)
            {
                /* The read_ptr will not point to EOF journal as that of the case of calling ffs_GetFileSize(), so set the read ptr directly/explicitly*/
                ffs_SetJournalReadPosition(file_Info.offset.first_data_journal_offset);
                file_size = file_Info.file_journal.file_length;
                /*Since only refer RAM copy, update the varriables here which are all updated inside ffs_ReadJournal() while call ffs_GetFileSize() */
                f_last_read_file_id = file_Info.file_journal.file_id;
                f_last_read_data_offset = 0;

                FFS_LOG(("file_size[%u] offset[%u] first_data_journal_offset[%u]", file_size, offset, file_Info.offset.first_data_journal_offset));
            }
            else
            {
                FFS_LOG(("first_data_jour_offset[0x%X]", file_Info.offset.first_data_journal_offset));
                ret = FFS_ERR_END_OF_FILE;
            }
        }
#else
        ret = ffs_GetFileSize(file_id, &file_size);
#endif /*FFS_READ_CACHE_ENABLE*/

        if (ret == FFS_ERR_OK)
        {
            /* Within bounds of file size? */
            if ((offset + length) <= file_size)
            {
                /* Note: By reading the file size, the current journal read
                 *       position is just following the file journal.
                 *       This means there is no need to rewind the read
                 *       position. */

                FFS_JOURNAL *header;
                file_data_read=0;
                /* Clear the user data buffer to FFh as this is the default
                 * data value if no journals cover the requested buffer. */
                (void)memset(data, 0xFF, length);

                header = ffs_ReadJournal(FALSE);
                while (header != 0)
                {
                    switch (header->journal_type)
                    {
                    case FFS_JTYPE_FILE_DATA:
                        /* Matching file_id? */

#ifdef FFS_MORE_DEBUGS
                        FFS_LOG(("ffsread.c : ffs_ReadFile : FFS_JTYPE_FILE_DATA"));
#endif
                        if (header->file_data.file_id == file_id)
                        {
#ifdef FFS_MORE_DEBUGS
                            FFS_LOG(("ffsread.c : ffs_ReadFile : header->file_data.file_id == file_id"));
#endif
                            /* Does this journal overlap the user buffer range? */
                            if ((header->file_data.offset < (offset + length))
                                && ((header->file_data.offset + header->file_data.data_length) > offset))
                            {
                                ULONG source_data_offset, dest_data_offset;
                                USHORT copy_bytes;

                                /* Calc the offset into the journal data */
                                if (header->file_data.offset < offset)
                                {
                                    source_data_offset = offset - header->file_data.offset;
                                    dest_data_offset = 0;
                                }
                                else
                                {
                                    source_data_offset = 0;
                                    dest_data_offset = header->file_data.offset - offset;
                                }

                                /* Calc the number of bytes to copy from the
                                 * journal data. */
                                if (header->file_data.offset + header->file_data.data_length > offset + length)
                                {
                                    copy_bytes = (USHORT)(header->file_data.data_length - ((header->file_data.offset + header->file_data.data_length) - (offset + length)) - source_data_offset);
                                }
                                else
                                {
                                    copy_bytes = (USHORT)(header->file_data.data_length - source_data_offset);
                                }

                                /* Perform the copy */
                                (void)memcpy(data + dest_data_offset, header->file_data.data + source_data_offset, copy_bytes);
                                if((dest_data_offset+copy_bytes)>file_data_read)
                                {
                                    file_data_read= (dest_data_offset+copy_bytes);
                                }
                            }
                        }
                        break;


                    case FFS_JTYPE_COMPACT_FILE_DATA:
                        /* Matching file_id? */
#ifdef FFS_MORE_DEBUGS
                        FFS_LOG(("ffsread.c : ffs_ReadFile : FFS_JTYPE_COMPACT_FILE_DATA"));
#endif
                        if (f_last_read_file_id == file_id)
                        {
                            ULONG cfd_offset = f_last_read_data_offset - header->compact_file_data.data_length;

#ifdef FFS_MORE_DEBUGS
                            FFS_LOG(("ffsread.c : ffs_ReadFile : f_last_read_file_id == file_id"));
                            FFS_LOG(("ffsread.c : ffs_ReadFile : f_last_read_data_offset[%u] compact_file_data_length[%u]", f_last_read_data_offset, header->compact_file_data.data_length));
#endif
                            /* Does this journal overlap the user buffer range? */
                            if ((cfd_offset < (offset + length))
                                && ((cfd_offset + header->compact_file_data.data_length) > offset))
                            {
                                ULONG source_data_offset, dest_data_offset;
                                USHORT copy_bytes;

                                /* Calc the offset into the journal data */
                                if (cfd_offset < offset)
                                {
                                    source_data_offset = offset - cfd_offset;
                                    dest_data_offset = 0;
                                }
                                else
                                {
                                    source_data_offset = 0;
                                    dest_data_offset = cfd_offset - offset;
                                }

                                /* Calc the number of bytes to copy from the
                                 * journal data. */
                                if ((cfd_offset + header->compact_file_data.data_length) > (offset + length))
                                {
                                    copy_bytes = (USHORT)(header->compact_file_data.data_length - ((cfd_offset + header->compact_file_data.data_length) - (offset + length)) - source_data_offset);
                                }
                                else
                                {
                                    copy_bytes = (USHORT)(header->compact_file_data.data_length - source_data_offset);
                                }

                                /* Perform the copy */
                                (void)memcpy(data + dest_data_offset, header->compact_file_data.data + source_data_offset, copy_bytes);
                                if((dest_data_offset+copy_bytes)>file_data_read)
                                {
                                    file_data_read= (dest_data_offset+copy_bytes);
                                }

                            }
                        }
                        break;


                    default:
                        /* Ignore all other journal types */
                        break;
                    }

                    /* Check for error condition */
                    if (ret != FFS_ERR_OK)
                    {
                        break;
                    }

                    /* Read the next journal */
                    header = ffs_ReadJournal(FALSE);
                }
            }
            else
            {
                ret = FFS_ERR_PARAMETER;
            }
        }
    }
    else
    {
        FFS_LOG(("ffs_ReadFile FFS_ERR_PARAMETER"));
        ret = FFS_ERR_PARAMETER;
    }

    FFS_APIEXIT(("ffs_ReadFile ret=%d", ret));

    return ret;
}

#endif /*FFS_USED*/

