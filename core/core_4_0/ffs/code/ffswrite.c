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
*  File Name           :  ffswrite.c
*  Author              :  Luc Kennedy-Lamb
*  Originated          :  12/08/2005
*
*  Description         :  FFS writing functions.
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

/* Intermodule includes */
#include "ffs.h"

/* Intramodule includes */
#include "ffs_int.h"
#include "ffs_tif.h"
#include "ffs_cfg.h"
#include "ffsramls.h"



/******************************************
 *
 * Constants
 *
 ******************************************/

/* The minimum number of matching bytes in a block before the write
 * operation is split to exclude them. */
#define FFS_MIN_MATCHING_BYTES_FOR_EXCLUSION    (FFS_BARE_SIZEOF_FILE_DATA_HEADER + 1)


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

/* Holds the file_id from last written journal. */
static USHORT f_last_written_file_id;

/* Holds the file position offset of the last write coupled with the
 * f_last_written_file_id. */
static ULONG f_last_written_data_offset;


/******************************************
 *
 * Local Functions
 *
 ******************************************/

static FFS_ERROR f_WriteFile(const USHORT file_id, const ULONG offset,
                             const UBYTE *data, const ULONG length);



/****************************************************************************
 *
 *  Function Name : ffs_WriteFile
 *  Description   : Writes a block of data to a file.
 *
 *                  If the macro FFS_REMOVE_DUPLICATE_BYTE_WRITES is defined
 *                  then the data being written is first compared with the
 *                  current file data.  Duplicate data (where ever possible)
 *                  is removed from the data block.  This may include splitting
 *                  the write operation into two or more write operations
 *                  based on the number of mid-data block duplicate bytes
 *                  and the efficiency in removing them compared to the
 *                  overhead of a new file data or compact file data header.
 *
 *  Arguments In  : file_id         File identifier.
 *                  offset          The byte offset into the file
 *                  length          The length of the block.
 *                  data            File data.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_OUT_OF_SPACE - Volume full.
 *                  FFS_ERR_END_OF_FILE - Attempted to write beyond end of file.
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *                  FFS_ERR_FILE_NOT_FOUND - No matching file_id
 *
 ******************************************************************************/
FFS_ERROR ffs_WriteFile(const USHORT file_id, const ULONG offset,
                        const UBYTE *data, const ULONG length)
{
    FFS_ERROR ret;
    ULONG file_size;


    FFS_APIENTER(("ffs_WriteFile(file_id=%u, offset=%u, data=0x%08x, length=%u)", file_id, offset, data, length));

    ret = ffs_GetFileSize(file_id, &file_size);

    if (ret == FFS_ERR_OK )
    {
        /* Check the bounds of the write are within file limits */
        if ((offset + length) <= file_size)
        {

#ifdef FFS_REMOVE_DUPLICATE_BYTE_WRITES

#ifdef FFS_USED
/* nazeel added : this was added to prevent a 64KB buffer from being
                                       created & save valuable RAM space*/

            UBYTE *buf;     /* Working buffer */
            USHORT buf_len; /* Working buffer length */

            buf = ffs_GetWorkingBuffer(&buf_len);
            FFS_LOG(("Got working buffer of %d bytes", buf_len));
            if (buf != 0)
            {
                /* Current pointers, positions and lengths; */
                UBYTE *current_data = (UBYTE*)data;
                ULONG current_offset = offset;
                ULONG current_length = length;
                ULONG this_compare_read;
                ULONG new_write_length = 0;
                ULONG i;
                BOOLEAN skip_mode = TRUE;
                ULONG contiguous_matching_bytes = 0;

                /* This flag is essential because we share the working
                 * buffer with the consolidation process. */
                ffs_ResetConsolidationPerformedFlag();

                /* Continue comparison until all bytes have been checked. */
                while (current_length > 0)
                {
                    /* Determine the number of bytes to be read for this
                     * next comparison. */
                    if (buf_len < current_length)
                    {
                        this_compare_read = buf_len;
                    }
                    else
                    {
                        this_compare_read = current_length;
                    }

                    FFS_LOG(("Reading %d bytes from file", this_compare_read));

                    ret = ffs_ReadFile(file_id, current_offset, buf, this_compare_read);
                    if (ret != FFS_ERR_OK)
                    {
                        /* Corrupt file, so don't bother comparing any further.
                         * Just write everything out from hereon.*/
                        break;
                    }

                    i = 0;

                    do
                    {
                        /* Are we in skip mode? - Where we advance all pointers
                         * over matching bytes... */
                        if (skip_mode == TRUE)
                        {
                            for (; i < this_compare_read; i++)
                            {
                                /* Matching byte? */
                                if (buf[i] == current_data[0])
                                {
                                    /* Advance all pointers and positions by 1 byte */
                                    current_data++;
                                    current_offset++;
                                    current_length--;
                                }
                                else
                                {
                                    /* Change to New Write Mode */
                                    skip_mode = FALSE;
                                    new_write_length = 0;
                                    contiguous_matching_bytes = 0;

                                    FFS_LOG(("Switching to NewWriteMode at offset %d", current_offset));

                                    break;
                                }
                            }
                        }

                        if (skip_mode == FALSE)
                        {
                            /* We are in New Write Mode - Where we scan forward
                             * until a series of matching bytes (of a minimum length)
                             * are found. */

                            for (; i < this_compare_read; i++)
                            {
                                /* Non-matching byte? */
                                if (buf[i] != current_data[new_write_length])
                                {
                                    new_write_length++;
                                    current_length--;

                                    contiguous_matching_bytes = 0;
                                }
                                else
                                {
                                    new_write_length++;
                                    current_length--;

                                    contiguous_matching_bytes++;

                                    if (contiguous_matching_bytes >= (ULONG)FFS_MIN_MATCHING_BYTES_FOR_EXCLUSION)
                                    {
                                        /* Pull back the counters to exclude
                                         * the matching duplicate bytes */
                                        new_write_length -= contiguous_matching_bytes - 1;
                                        current_length += contiguous_matching_bytes - 1;
                                        i -= contiguous_matching_bytes - 1;
                                        i++;    /* Because the increment is
                                                 * missed later by the break
                                                 * below. */

                                        FFS_LOG(("Writing %d bytes at offset %d", new_write_length, current_offset));

                                        ret = f_WriteFile(file_id,
                                                          current_offset,
                                                          current_data,
                                                          new_write_length);
                                        if (ret != FFS_ERR_OK)
                                        {
                                            break;
                                        }

                                        /* Update pointers after write */
                                        current_data += new_write_length;
                                        current_offset += new_write_length;
                                        skip_mode = TRUE;

                                        new_write_length = 0;

                                        FFS_LOG(("Switching to SkipMode at offset %d", current_offset));

                                        /* If the write included a consolidation
                                         * process then our read compare buffer
                                         * is invalidated - refill it. */
                                        if (ffs_ConsolidationPerformedFlag() == TRUE)
                                        {
                                            ffs_ResetConsolidationPerformedFlag();
                                            i = this_compare_read;
                                            break;
                                        }
                                        break;
                                    }
                                }
                            }
                        }

                    } while ((i < this_compare_read) && (ret == FFS_ERR_OK));
                }

                /* Check for a trailing write operation.  This occurs if
                 * we were still comparing bytes for writing when the
                 * compare data ran out. */
                if ((new_write_length > 0) && (ret == FFS_ERR_OK))
                {
                    FFS_LOG(("Writing %d bytes at offset %d (final)", new_write_length, current_offset));

                    ret = f_WriteFile(file_id, current_offset, current_data, new_write_length);
                }

                ffs_ReleaseWorkingBuffer(buf);
            }
#endif /*FFS_USED */
#else /* FFS_REMOVE_DUPLICATE_BYTE_WRITES */

            /* Without duplicate byte data scanning and removal */

            ret = f_WriteFile(file_id, offset, data, length);



#endif /* FFS_REMOVE_DUPLICATE_BYTE_WRITES */

        }
        else
        {
            ret = FFS_ERR_END_OF_FILE;
        }
    }

    FFS_APIEXIT(("ffs_WriteFile ret=%d", ret));

    return ret;
}


/****************************************************************************
 *
 *  Function Name : f_WriteFile
 *  Description   : Writes a block of data to a file.
 *
 *                  This function will look at the size of the write operation
 *                  and if necessary split the write operation into two or
 *                  more journals.  Each file data journal can hold a maximum
 *                  of 64Kb of data.
 *
 *                  If the write operation would straddle a non-contiguous
 *                  flash sector address then the write is either pre-padded
 *                  with padding journals or split into two write operations
 *                  depending on the most efficient use of the flash space.
 *
 *  Arguments In  : file_id         File identifier.
 *                  offset          The byte offset into the file
 *                  length          The length of the block.
 *                  data            File data.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_OUT_OF_SPACE - Volume full.
 *                  FFS_ERR_END_OF_FILE - Attempted to write beyond end of file.
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *                  FFS_ERR_FILE_NOT_FOUND - No matching file_id
 *
 ******************************************************************************/
FFS_ERROR f_WriteFile(const USHORT file_id, const ULONG offset,
                      const UBYTE *data, const ULONG length)
{
    FFS_ERROR ret = FFS_ERR_OK;
    FFS_JOURNAL journal;

    /* Current pointers, positions and lengths; */
    UBYTE *current_data = (UBYTE*)data;
    ULONG length_remaining = length;
    ULONG data_offset = offset;
    USHORT this_write_length;
    BOOLEAN use_compact_version;
    BOOLEAN compact_version_possible;
    ULONG contiguous_bytes;
    ULONG shortest_possible;
    ULONG journal_header_length;
    ULONG space_check_bytes;
    LONG relative_offset;

#ifdef FFS_READ_CACHE_ENABLE
    FFS_ACTIVE_FILES_RAM_LIST   file_Info = {0};
    MEMORY_TAG                  tag_found = NULL;
#endif /*FFS_READ_CACHE_ENABLE*/

    FFS_APIENTER(("f_WriteFile(file_id=%u, offset=%u, data=0x%08x, length=%u)", file_id, offset, data, length));


    /* Continue to write file data journals until all data has been
     * saved to the FFS volume */
    while (length_remaining > 0 )
    {
        /* Get the number of bytes until the next discontinuity */
        contiguous_bytes = ffs_GetBytesToNextSectorWrap(ffs_GetJournalWritePosition());

        /* Is the last written file_id matching and file data offset
         * within limits to make a compact file data journal possible?
         * Note: The data length is ignored, because even if > 0xff
         *       then a compact write may occur before a discontinuity.*/
        relative_offset = (LONG)data_offset - (LONG)f_last_written_data_offset;
        if ((f_last_written_file_id == file_id)
            && (relative_offset <= FFS_COMPACT_FILE_DATA_MAX_OFFSET)
            && (relative_offset >= FFS_COMPACT_FILE_DATA_MIN_OFFSET))
        {
            compact_version_possible = TRUE;
            /* At least one byte of data must is appended to the header. */
            shortest_possible = FFS_BARE_SIZEOF_COMPACT_FILE_DATA_HEADER + 1;
        }
        else
        {
            compact_version_possible = FALSE;
            /* At least one byte of data must is appended to the header. */
            shortest_possible = FFS_BARE_SIZEOF_FILE_DATA_HEADER + 1;
        }

        /* If the shortest possible journal doesn't fit then a
         * padding journal is written to take the journal write
         * position top the start of the next flash sector. */
        if (shortest_possible > contiguous_bytes)
        {
            /* Special case for a 1 byte fill */
            if (contiguous_bytes == 1)
            {
                journal.journal_type = (UBYTE)FFS_JTYPE_PADDING_1BYTE;
                ret = ffs_WriteJournal(&journal, 0);
            }
            else
            {
                journal.journal_type = (UBYTE)FFS_JTYPE_PADDING_MULTIBYTE;
                journal.padding_multibyte.length = (UBYTE)(contiguous_bytes - FFS_BARE_SIZEOF_PADDING_MULTIBYTE_HEADER);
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

        /* Determine if a compact file header can/must be used. */
        if ((compact_version_possible == TRUE)
            && (((contiguous_bytes <= (ULONG)(FFS_BARE_SIZEOF_COMPACT_FILE_DATA_HEADER + FFS_MAX_COMPACT_FILE_DATA_LENGTH)))
                || (length_remaining <= FFS_MAX_COMPACT_FILE_DATA_LENGTH)))
        {
            use_compact_version = TRUE;
            journal_header_length = FFS_BARE_SIZEOF_COMPACT_FILE_DATA_HEADER;
        }
        else
        {
            use_compact_version = FALSE;
            journal_header_length = FFS_BARE_SIZEOF_FILE_DATA_HEADER;
        }


        /* Determine how long this write will be */
        if ((length_remaining + journal_header_length) >= contiguous_bytes)
        {
            this_write_length = (USHORT)(contiguous_bytes - journal_header_length);
        }
        else
        {
            if (length_remaining > FFS_MAX_FILE_DATA_LENGTH)
            {
                this_write_length = FFS_MAX_FILE_DATA_LENGTH;
            }
            else
            {
                this_write_length = (USHORT)length_remaining;
            }
        }

        /* Check for enough space in the volume */
        if (use_compact_version == TRUE)
        {
            space_check_bytes = FFS_BARE_SIZEOF_COMPACT_FILE_DATA_HEADER + this_write_length;
        }
        else
        {
            space_check_bytes = FFS_BARE_SIZEOF_FILE_DATA_HEADER + this_write_length;
        }


        ret = ffs_CheckSpace(space_check_bytes, 0);

        if (ret == FFS_ERR_OK_CONSOLIDATED)
        {
            /* Re-evaluate the write operation because a consolidation
             * process occured. */
            continue;
        }

        if (ret == FFS_ERR_OK)
        {
            ULONG checksum_length;

            if (use_compact_version == TRUE)
            {
                journal.journal_type = (UBYTE)FFS_JTYPE_COMPACT_FILE_DATA;
                journal.compact_file_data.relative_offset = (BYTE)((LONG)data_offset - (LONG)f_last_written_data_offset);
                journal.compact_file_data.data_length = (UBYTE)this_write_length;
                checksum_length = (UBYTE*)&journal.compact_file_data.data[0] - (UBYTE*)&journal.compact_file_data.relative_offset;
                journal.compact_file_data.checksum = ffs_CalcChecksum(&journal.compact_file_data.relative_offset,
                                                                      checksum_length,
                                                                      current_data,
                                                                      this_write_length);
                FFS_LOG(("Writing compact journal of %d bytes", this_write_length));
            }
            else
            {
                journal.journal_type = (UBYTE)FFS_JTYPE_FILE_DATA;
                journal.file_data.file_id = file_id;
                journal.file_data.offset = data_offset;
                journal.file_data.data_length = this_write_length;
                checksum_length = (UBYTE*)&journal.file_data.data[0] - (UBYTE*)&journal.file_data.file_id;
                journal.file_data.checksum = ffs_CalcChecksum(&journal.file_data.file_id,
                                                              checksum_length,
                                                              current_data,
                                                              this_write_length);
                FFS_LOG(("Writing data journal of %d bytes", this_write_length));

            }

#ifdef FFS_READ_CACHE_ENABLE

            /* First check whether the offset of the first data journal of the file we are going to write
            * in the flash already updated or not. if it is not updated so far, then update it.
            * (ie-file already created but no data were written so far)
            */
            ret = ffs_FindFileFromActiveList(file_id, NULL, &file_Info, &tag_found);
            FFS_LOG(("tag_found[0x%X] first_data_jour_offset[0x%X]", tag_found, file_Info.offset.first_data_journal_offset));
            if((ret == FFS_ERR_OK) && (tag_found != NULL))
            {
                if (file_Info.offset.first_data_journal_offset == FFS_INVALID_FIRST_DATA_JOURNAL_OFFSET)
                {
                    ret = ffs_SetDataOffsetInActiveList(file_id, ffs_GetJournalWritePosition());
                }
            }
#endif /*FFS_READ_CACHE_ENABLE*/
            /* Save to flash */
            ret = ffs_WriteJournal(&journal, current_data);
        }
        else
        {
            /* No space - stop any further writes */
            break;
        }

        /* Lower the remaining write byte count */
        length_remaining -= this_write_length;
        current_data += this_write_length;
        data_offset += this_write_length;
    }

    FFS_APIEXIT(("f_WriteFile ret=%d", ret));

    return ret;
}


/****************************************************************************
 *
 *  Function Name : ffs_WriteFileJournal
 *  Description   : Writes a new file journal to the end of the journal area.
 *                  A padding journal is inserted if the file journal doesn't
 *                  fit as a contiguous journal before the next flash sector
 *                  address break.
 *
 *  Arguments In  : header      Pointer to the FFS file journal.
 *                  payload     Pointer to the filename.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_PARAMETER    - One or more parameters are wrong.
 *                  FFS_ERR_OUT_OF_SPACE - The journaling area is full and
 *                                         cannot be consolidated.
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *
 ******************************************************************************/
FFS_ERROR ffs_WriteFileJournal(const FFS_JOURNAL *header,
                               const UBYTE *filename, ULONG* header_position)
{
    FFS_ERROR ret = FFS_ERR_OK;
    ULONG contiguous_bytes;

    FFS_APIENTER(("ffs_WriteFileJournal(header=0x%08x, filename=\"%s\")", header, filename));

    /* Need to pad out before next sector address wrap point? */
    contiguous_bytes = ffs_GetBytesToNextSectorWrap(ffs_GetJournalWritePosition());
    if (contiguous_bytes < (ULONG)(FFS_BARE_SIZEOF_FILE_HEADER + header->file.filename_length))
    {
        FFS_JOURNAL journal;

        FFS_LOG(("Pre-padding file journal with %d bytes", contiguous_bytes));

        if (contiguous_bytes == 1)
        {
            journal.journal_type = (UBYTE)FFS_JTYPE_PADDING_1BYTE;
            ret = ffs_WriteJournal(&journal, 0);
        }
        else
        {
            journal.journal_type = (UBYTE)FFS_JTYPE_PADDING_MULTIBYTE;
            journal.padding_multibyte.length = (UBYTE)(contiguous_bytes - FFS_BARE_SIZEOF_PADDING_MULTIBYTE_HEADER);
            ret = ffs_WriteJournal(&journal, 0);
        }
    }

    /* OK to write file journal?
     * ret can only be in error if a padding journal write failed above,
     * otherwise it is OK to write the file journal. */
    if (ret == FFS_ERR_OK)
    {
#ifdef FFS_READ_CACHE_ENABLE
         *header_position = ffs_GetJournalWritePosition();
#endif/*FFS_READ_CACHE_ENABLE*/
        ret = ffs_WriteJournal(header, filename);
    }

    FFS_APIEXIT(("ffs_WriteFileJournal ret=%d", ret));

    return ret;
}


/****************************************************************************
 *
 *  Function Name : ffs_WriteJournal
 *  Description   : Writes a new journal to the end of the journal area.
 *
 *  Arguments In  : header      Pointer to the FFS journal header.
 *                  payload     Pointer to the optional payload data.
 *                              This argument is only valid on some journals.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_PARAMETER    - One or more parameters are wrong.
 *                  FFS_ERR_OUT_OF_SPACE - The journaling area is full and
 *                                         cannot be consolidated.
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *
 ******************************************************************************/
FFS_ERROR ffs_WriteJournal(const FFS_JOURNAL *header,
                           const UBYTE *payload)
{
    FFS_ERROR ret;

#ifdef FFS_DEBUG
    ULONG write_offset = ffs_GetJournalWritePosition();
#endif

    /*FFS_APIENTER(("ffs_WriteJournal(type=%d, payload=0x%08x)", header->journal_type, payload));*/

    if (header != 0)
    {
        ULONG checksum_position;
        ULONG new_pos;

        switch (header->journal_type)
        {
        case FFS_JTYPE_VOLUME:
            ret = ffs_WriteAppendData(header, FFS_BARE_SIZEOF_VOLUME_HEADER);
            break;


        case FFS_JTYPE_PADDING_1BYTE:
            ret = ffs_WriteAppendData(header, FFS_BARE_SIZEOF_PADDING_1BYTE_HEADER);
            break;


        case FFS_JTYPE_PADDING_MULTIBYTE:
            ret = ffs_WriteAppendData(header, FFS_BARE_SIZEOF_PADDING_MULTIBYTE_HEADER);
            if (header->padding_multibyte.length > 0)
            {
                /* Advance write position beyond the multi-byte padding */
                new_pos = ffs_GetJournalWritePosition() + header->padding_multibyte.length;
                ffs_SetJournalWritePosition(new_pos);
            }
            break;


        case FFS_JTYPE_FILE:
            /* Remember where to write the checksum byte after all writes */
            checksum_position = ffs_GetJournalWritePosition()
                                + ((UBYTE*)&header->file.checksum - (UBYTE*)&header->file);

            /* Write Journal Type */
            ret = ffs_WriteAppendData(header, ((UBYTE*)&header->file.checksum - (UBYTE*)&header->file));
            if (ret == FFS_ERR_OK)
            {
                /* Advance the write position to skip the checksum. */
                new_pos = ffs_GetJournalWritePosition()
                          + ((UBYTE*)&header->file.file_id - (UBYTE*)&header->file.checksum);
                ffs_SetJournalWritePosition(new_pos);

                /* Write remaining File Journal structure */
                ret = ffs_WriteAppendData(&header->file.file_id,
                                          (UBYTE*)&header->file.filename[0] - (UBYTE*)&header->file.file_id);
                if (ret == FFS_ERR_OK)
                {
                    /* Write filename payload */
                    ret = ffs_WriteAppendData(payload,
                                              header->file.filename_length);
                    if (ret == FFS_ERR_OK)
                    {
                        /* Write checksum byte with MSB=0 for write verified */
                        ret = ffs_WriteAbsData(checksum_position,
                                               &header->file.checksum,
                                               sizeof(header->file.checksum));
                        if (ret == FFS_ERR_OK)
                        {
                            f_last_written_file_id = header->file.file_id;
                            f_last_written_data_offset = 0;
                        }
                    }
                }
            }
            break;


        case FFS_JTYPE_FILE_DATA:
            /* Remember where to write the checksum byte after all writes */
            checksum_position = ffs_GetJournalWritePosition()
                                + ((UBYTE*)&header->file_data.checksum - (UBYTE*)&header->file_data);

            /* Write Journal Type */
			ret = ffs_WriteAppendData(header, ((UBYTE*)&header->file_data.checksum - (UBYTE*)&header->file_data));   /* 4 byte journal type */
            if (ret == FFS_ERR_OK)
            {
                /* Advance the write position to skip the checksum. */
                new_pos = ffs_GetJournalWritePosition()
                          + ((UBYTE*)&header->file.file_id - (UBYTE*)&header->file.checksum);
                ffs_SetJournalWritePosition(new_pos);

                /* Write remaining File Data Journal structure */
                ret = ffs_WriteAppendData(&header->file_data.file_id,
                                          (UBYTE*)&header->file_data.data[0] - (UBYTE*)&header->file_data.file_id);
                if (ret == FFS_ERR_OK)
                {
                    /* If the payload is missing, this journal write is from
                     * the consolidation process so we just skip the payload
                     * and checksum writes. */
                    if (payload != 0)
                    {
                        /* Write data payload */

                        ret = ffs_WriteAppendData(payload,
                                                  header->file_data.data_length);

                        if (ret == FFS_ERR_OK )
                        {
                            /* Write checksum byte with MSB=0 for write verified */
                            ret = ffs_WriteAbsData(checksum_position,
                                                   &header->file_data.checksum,
                                                   sizeof(header->file_data.checksum));
                            if (ret == FFS_ERR_OK)
                            {
                                f_last_written_file_id = header->file_data.file_id;
                                f_last_written_data_offset = header->file_data.offset
                                                             + header->file_data.data_length;
                            }
                        }
                    }
                }
            }
            break;


        case FFS_JTYPE_COMPACT_FILE_DATA:
            /* Remember where to write the checksum byte after all writes */
            checksum_position = ffs_GetJournalWritePosition()
                                + ((UBYTE*)&header->compact_file_data.checksum - (UBYTE*)&header->compact_file_data);

            /* Write Journal Type */
			ret = ffs_WriteAppendData(header, ((UBYTE*)&header->compact_file_data.checksum - (UBYTE*)&header->compact_file_data));   /* 4 byte journal type */
            if (ret == FFS_ERR_OK)
            {
                /* Advance the write position to skip the checksum. */
                new_pos = ffs_GetJournalWritePosition()
                          + ((UBYTE*)&header->file.file_id - (UBYTE*)&header->file.checksum);
                ffs_SetJournalWritePosition(new_pos);

                /* Write remaining Compact File Data Journal structure */
                ret = ffs_WriteAppendData(&header->compact_file_data.relative_offset,
                                          (UBYTE*)&header->compact_file_data.data[0] - (UBYTE*)&header->compact_file_data.relative_offset);
                if (ret == FFS_ERR_OK)
                {
                    /* If the payload is missing, this journal write is from
                     * the consolidation process so we just skip the payload
                     * and checksum writes. */
                    if (payload != 0)
                    {
                        /* Write data payload */
                        ret = ffs_WriteAppendData(payload,
                                                  header->compact_file_data.data_length);
                        if (ret == FFS_ERR_OK)
                        {
                            /* Write checksum byte with MSB=0 for write verified */
                            ret = ffs_WriteAbsData(checksum_position,
                                                   &header->compact_file_data.checksum,
                                                   sizeof(header->compact_file_data.checksum));
                            if (ret == FFS_ERR_OK)
                            {
                                LONG temp_offset;

                                if (header->compact_file_data.relative_offset >= 0)
                                {
                                    temp_offset = (LONG)header->compact_file_data.relative_offset;
                                    f_last_written_data_offset += (ULONG)temp_offset;
                                }
                                else
                                {
                                    /* To avoid LINT errors the signed char
                                     * relative_offset is turned into an
                                     * unsigned long. */
                                    temp_offset = (LONG)(header->compact_file_data.relative_offset * -1);
                                    f_last_written_data_offset -= (ULONG)temp_offset;
                                }
                                f_last_written_data_offset += header->compact_file_data.data_length;
                            }
                        }
                    }
                }
            }
            break;


        case FFS_JTYPE_DELETED_FILE:
            /* Not allowed to be written like this.  Delete file journals are
             * single byte modified file journals. */
        default:
            ret = FFS_ERR_PARAMETER;
            break;
        }

#ifdef FFS_TIF_DEBUG
        if (ret == FFS_ERR_OK)
        {
            ffstif_NotifyJournal((UBYTE)header->journal_type,
                                 ffs_GetJournalLength(header),
                                 write_offset,
                                 ffs_MapVolumePositionToAddress(write_offset),
                                 f_last_written_file_id);
        }
#endif /* FFS_TIF_DEBUG */

        /* CQ79113
         * Ensure the next journal position is aligned in flash by
         * advancing the write position.  The only exception is if we detect
         * that a file data or compact file data journal is being written
         * without a payload.  This special case is used by the consolidation
         * funtion. */
        if (!((payload == 0) &&
             ((header->journal_type == (UBYTE)FFS_JTYPE_FILE_DATA) || 
             (header->journal_type == (UBYTE)FFS_JTYPE_COMPACT_FILE_DATA))))
        {
            new_pos = ffs_GetJournalWritePosition();
            if ((new_pos % FFS_DATA_ALIGNMENT) != 0)
            {
                new_pos += FFS_DATA_ALIGNMENT - (new_pos % FFS_DATA_ALIGNMENT);

                ffs_SetJournalWritePosition(new_pos);
            }
        }
    }
    else
    {
        ret = FFS_ERR_PARAMETER;
    }

    /*FFS_APIEXIT(("ffs_WriteJournal", ret));*/

    return ret;
}


/****************************************************************************
 *
 *  Function Name : ffs_WriteAppendData
 *  Description   : Appends a block of data to the journal area.  The currrent
 *                  write position is advanced by the specified byte length.
 *
 *  Arguments In  : data        Pointer to the data.
 *                  length      Byte length of the data to write.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_PARAMETER    - One or more parameters are wrong.
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *
 ******************************************************************************/
FFS_ERROR ffs_WriteAppendData(const void *data, const ULONG length)
{
    FFS_ERROR  ret = FFS_ERR_OK;

    /*FFS_APIENTER(("ffs_WriteAppendData(length=%d)", length));*/

    if ((data != 0) && (length > 0))
    {
        ULONG volume_write_pos = ffs_GetJournalWritePosition();

        /*FFS_LOG(("appending at pos[%d]", volume_write_pos));*/

        ret = ffs_WriteAbsData(volume_write_pos, data, length);

        if (ret == FFS_ERR_OK)
        {
            volume_write_pos += length;
            ffs_SetJournalWritePosition(volume_write_pos);
        }
    }
    else
    {
        ret = FFS_ERR_PARAMETER;
    }

    /*FFS_APIEXIT(("ffs_WriteAppendData", ret));*/

    return ret;
}


/****************************************************************************
 *
 *  Function Name : ffs_WriteAbsData
 *  Description   : Writes a block of data to an absolute position in the
 *                  FFS volume.
 *                  It does not change the current flash write position used
 *                  for appending data.
 *
 *  Arguments In  : position    Absolute volume position.
 *                  data        Pointer to the data.
 *                  length      Byte length of the data to write.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_PARAMETER    - One or more parameters are wrong.
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *
 ******************************************************************************/
FFS_ERROR ffs_WriteAbsData(const ULONG position, const void *data, const ULONG length)
{
    FFS_ERROR  ret = FFS_ERR_OK;

#ifdef FFS_MORE_DEBUGS
    UBYTE *temp_ptr = NULL;
    ULONG temp_i = 0;
    int sector_Ix = 0;
#endif
/*    FFS_APIENTER("ffs_WriteAbsData");*/

    if ((data != 0) && (length > 0))
    {
        HDI_STATUS status;
        void *flash_addr;
        ULONG authorisation;

        status = HDIGetFlashAuthorisation(&authorisation);
#ifdef FFS_MORE_DEBUGS
        FFS_LOG(("ffswrite.c : ffs_WriteAbsData() : HDIGetFlashAuthorisation() returned status=%d", status));
#endif
        if (status == OK)
        {
            ULONG write_position = position;
            ULONG bytes_remaining = length;
            ULONG sector_bytes_remaining;
            UBYTE *current_data = (UBYTE*)data;
            ULONG this_write_length;

            while (bytes_remaining > 0)
            {
                flash_addr = ffs_MapVolumePositionToAddress(write_position);

                if (flash_addr != 0)
                {
                    /* Determine if this write operation spans flash sectors. */
                    sector_bytes_remaining = ffs_GetBytesToNextSector(write_position);

                    /* Determine the number of bytes to write */
                    if (bytes_remaining > sector_bytes_remaining)
                    {
                        this_write_length = sector_bytes_remaining;
                    }
                    else
                    {
                        this_write_length = bytes_remaining;
                    }

#ifdef FFS_MORE_DEBUGS
                    {
                        temp_ptr = (UBYTE *)flash_addr;                    
                        sector_Ix = ffs_MapVolumePositionToRemappedIndex(write_position);
                                                                                                
                        FFS_LOG(("%d ffswrite.c : ffs_WriteAbsData : Base_ix %02d, Sec_Ix %02d, W_Pos %05d, W_Len %05d, Add 0x%08X\n",  
                                      __LINE__, 
                                      ffs_GetFFSVolumeBaseFlashSector(), 
                                      sector_Ix, 
                                      write_position,  
                                      this_write_length, 
                                      temp_ptr));
                                                                                                
                       for(temp_i = 0; temp_i < this_write_length; ++temp_i)
                       {
                            if(temp_ptr[temp_i] != 0xFF)
                            {
                                FFS_LOG((" %d ffswrite.c : ffs_WriteAbsData : SUSPICIOUS !!! Not valid Cell - %03d 0x%02X ",__LINE__, temp_i, temp_ptr[temp_i]));
                                {
#ifdef FFS_DUMP_ANALYSIS
                                    ffs_dump_entire_content();
#endif
                                    break;
                                }
                            }
                        }
                    }
#endif

/*                    FFS_LOG(("flash_addr=%d this_write_length=%d", flash_addr, this_write_length));*/

                    status = HDIProgramFlash(flash_addr,
                                             (UBYTE*)current_data,
                                             this_write_length,
                                             authorisation);
#ifdef FFS_MORE_DEBUGS
                    FFS_LOG(("ffswrite.c : ffs_WriteAbsData : HDIProgramFlash() returned status=%d", status));
#endif

                    if (status == OK)
                    {
                        /* Advance the read pointer and write position. */
                        write_position += this_write_length;
                        current_data += this_write_length;
                        bytes_remaining -= this_write_length;
                    }
                    else
                    {
                        ret = FFS_ERR_FLASH_FAILED;
                        ffs_SetFlashDeviceFailureFlag();
                        break;
                    }
                }
                else
                {
                    /* Write position out of range */
                    ret = FFS_ERR_PARAMETER;
                    break;
                }
            }
        }
        else
        {
            ret = FFS_ERR_FLASH_FAILED;
            ffs_SetFlashDeviceFailureFlag();
        }
    }
    else
    {
        ret = FFS_ERR_PARAMETER;
    }

/*    FFS_APIEXIT("ffs_WriteAbsData", ret);*/

    return ret;
}


/****************************************************************************
 *
 *  Function Name : ffs_SetLastWrittenFileID
 *  Description   : Sets the file_id for the last written journal.
 *                  This file_id helps to determine if a file data write can
 *                  use a compact file data journal.
 *
 *  Arguments In  : file_id     The file identifier
 *                  offset      The file data offset
 *
 *  Modifies      : Static file copies of the write file_id and offset.
 *
 *  Returns       :
 *
 ******************************************************************************/
void ffs_SetLastWrittenFileID(USHORT file_id, ULONG offset)
{
    f_last_written_file_id = file_id;
    f_last_written_data_offset = offset;
}

#endif  /*FFS_USED*/

