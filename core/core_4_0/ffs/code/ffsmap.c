#include "ffsmap.h"

#ifdef FFS_CRC_ENABLED

#define FFS_UNKNOWN_JOURNAL_TYPE_LENGTH     0xFFFFFFFF

static USHORT	v1_gf_last_read_file_id;
static ULONG 	v1_gfile_data_read;
static ULONG 	v1_gf_last_read_data_offset;

#ifdef FFS_READ_CACHE_ENABLE

static MEMORY_TAG  f_ffs_vol_v1_active_list_first_file_tag  = NULL;
static MEMORY_TAG  f_ffs_vol_v1_active_list_last_file_tag	= NULL;

#endif /*FFS_READ_CACHE_ENABLE*/

/****************************************************************************
 *
 *  Function Name : FFS_StartMapper
 *  Description   : Start the mapping activity of the Old journals structures to the new one.
 *
 *  Arguments In  : void
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
void FFS_StartMapper(void)
{
	ULONG		space_required;
	FFS_ERROR	ret_value;

	space_required = ffs_getVolumeV2RequiredSpace();

	FFS_LOG(("FFS_StartMapper()-Space_required %d, Space_available %d, Position %d, remainingbytes %d",
				space_required,
				ffs_GetReservedConsolidationPositionStart(),
				ffs_GetJournalReadPosition(),
				ffs_GetBytesToNextSector(ffs_GetJournalReadPosition())));

	if((space_required == 0) ||
		((space_required > ffs_GetReservedConsolidationPositionStart()) ||
		(ffs_GetJournalReadPosition() + ffs_GetBytesToNextSector(ffs_GetJournalReadPosition()) + space_required) >
			ffs_GetFFSVolumeSize()))
	{
		FFS_LOG(("FFS_StartMapper()-Format Flash occured-Space_required %d, Space_available %d, Position %d, remainingbytes %d",
					space_required,
					ffs_GetReservedConsolidationPositionStart(),
					ffs_GetJournalReadPosition(),
					ffs_GetBytesToNextSector(ffs_GetJournalReadPosition())));
		ffs_Format();
	}
	else
	{
		ret_value = ffs_RemapVolumeV1ToVolumeV2();

		if(ret_value != FFS_ERR_OK)
		{
		FFS_LOG(("FFS_StartMapper()-Format Flash occured-Space_required %d, Space_available %d, Position %d, remainingbytes %d",
					space_required,
					ffs_GetReservedConsolidationPositionStart(),
					ffs_GetJournalReadPosition(),
					ffs_GetBytesToNextSector(ffs_GetJournalReadPosition())));
		ffs_Format();
		}
		FFS_LOG(("FFS_StartMapper()-Mapping completed - retvalue %d", ret_value));
	}
	return;
}

/****************************************************************************
 *
 *  Function Name : ffs_getVolumeV2RequiredSpace
 *  Description   : calculates the size required for the mapping activity
 *
 *  Arguments In  : void
 *
 *  Modifies      :
 *
 *  Returns       : size required
 *
 ******************************************************************************/
ULONG ffs_getVolumeV2RequiredSpace(void)
{
	BOOLEAN 				corrupt_length			= FALSE,
							first_file_jour_found	= FALSE;
	USHORT 					last_read_file_id       = 0;
	SHORT					diff_in_file_journal		= 0,
							diff_in_filedata_journal	= 0,
							diff_in_compactdatafile_journal	= 0;
	ULONG 					length					= 0,
							read_pos				= 0,
							file_journal_count			= 0,
							filedata_journal_count		= 0,
							compactfiledata_journal_count	= 0,
							space_occupied				= 0,
							space_required				= 0;
	FFS_VOLUME_V1_JOURNAL	*header					= NULL;
    FFS_VOLUME_V1_ACTIVE_FILES_RAM_LIST	file_Info 	= {0};
    MEMORY_TAG                  		tag_found 	= NULL;

    /* Reset the consolidation requirements */
    ffs_ResetConsolidationRequirements();

	/* Rewind read position to first journal */
	ffs_SetJournalReadPosition(0);

	/* Loop until a valid journal is found or no more journals exist. */
	do
	{
		/* Get current position */
		read_pos = ffs_GetJournalReadPosition();

		/* Get a physical address for this position */
		header = (FFS_VOLUME_V1_JOURNAL *)ffs_MapVolumePositionToAddress(read_pos);

		/* Check this read position is valid. */
		if (header == NULL)
		{
			FFS_LOG(("ffs_getVolumeV2RequiredSpace() Invalid Header"));
			break;
		}

#ifdef FFS_DEBUG
		if (((read_pos % FFS_DATA_ALIGNMENT) != 0)
			&& (header->journal_type != (UBYTE)FFS_JTYPE_PADDING_1BYTE)
			&& (header->journal_type != (UBYTE)FFS_JTYPE_PADDING_MULTIBYTE))
		{
			FFS_LOG(("ffs_getVolumeV2RequiredSpace() detected unaligned journal in flash (offset %d)", read_pos));
		}
#endif
		/* Check this read position is not too close to a non-contiguous sector boundary. */
		if (ffs_GetBytesToNextSectorWrap(read_pos) < ffs_GetMinVolumeV1JournalLength(header))
		{
			FFS_LOG(("ffs_getVolumeV2RequiredSpace() read_pos %d, SizeUp2NxtWrap %d",
								read_pos,
								ffs_GetBytesToNextSectorWrap(read_pos)));
			read_pos += ffs_GetBytesToNextSectorWrap(read_pos);
                        ffs_SetJournalReadPosition(read_pos);
			break;
		}

		/* Determine the overall length of this journal */
		length = ffs_GetVolumeV1JournalLength(header);

		/* End of journal area */
		if (length == 0)
		{
			FFS_LOG(("ffs_getVolumeV2RequiredSpace() End of journal, space_required %d", space_required));
			break;
		}

		/* Unknown journal? */
		if(length == FFS_UNKNOWN_JOURNAL_TYPE_LENGTH)
		{
			/* Scan forward byte by byte until a verifiable journal is found. */
			read_pos += FFS_DATA_ALIGNMENT;
			if(ffs_ScanForVolumeV1NextJournal(&read_pos) != FFS_ERR_OK)
			{
				ffs_SetJournalReadPosition(read_pos);
				FFS_LOG(("ffs_getVolumeV2RequiredSpace() - Found another volume journal at Pos %d", read_pos));
				break;
			}
			ffs_SetJournalReadPosition(read_pos);
			continue;
		}

		/* Check for corrupt journals.	This happens when a power failure
		 * occurs during the writing of the journal header for the types
		 * File, Deleted File, File Data and Compact File Data journals. */
		corrupt_length = FALSE;
		switch (header->journal_type)
		{
			case FFS_JTYPE_VOLUME:
			{
				space_required = space_required + length;
			}
			break;

			case FFS_JTYPE_FILE:
			{
				/* If the checksum does not verify, skip this file. */
				if (ffs_VerifyVolumeV1Checksum(header) == FALSE)
				{
					FFS_LOG(("ffs_getVolumeV2RequiredSpace() - Checksum failure for the journal %d", header->file.file_id));
					corrupt_length	= TRUE;
				}
				else
				{
                	/* Add the consolidation requirement for this file */
                	space_required += ffs_volume1_CalcConsolidationRequirement(header->file.filename, header->file.file_length);

					#ifdef FFS_READ_CACHE_ENABLE
					if(FFS_ERR_FILE_NOT_FOUND == ffs_VolumeV1FindFileFromActiveList(header->file.file_id, NULL, &file_Info, &tag_found))
				#endif /* FFS_READ_CACHE_ENABLE */
					{
					#ifdef FFS_READ_CACHE_ENABLE
                        (void)ffs_VolumeV1AppendFileInActiveList(&header->file, header->file.filename, read_pos);
                		last_read_file_id = header->file.file_id;
					#endif /*FFS_READ_CACHE_ENABLE*/

						first_file_jour_found = TRUE;
						++(file_journal_count);
					}
				}
			}
			break;

			case FFS_JTYPE_DELETED_FILE:
			{
				if (header->file.filename_length == 0xFFFF)
				{
					corrupt_length	= TRUE;
				}
			}
			break;

			case FFS_JTYPE_FILE_DATA:
			{
				if (ffs_VerifyVolumeV1Checksum(header) == FALSE)
				{
					FFS_LOG(("ffs_getVolumeV2RequiredSpace() - Checksum failure for the journal %d", header->file.file_id));
					corrupt_length 	= TRUE;
				}
				else
				{
					if(first_file_jour_found == TRUE)
					{
                        #ifdef FFS_READ_CACHE_ENABLE
                    	if(FFS_ERR_OK == ffs_VolumeV1FindFileFromActiveList(header->file_data.file_id, NULL, &file_Info, &tag_found))
                        #endif /* FFS_READ_CACHE_ENABLE */
                        	{
                    	#ifdef FFS_READ_CACHE_ENABLE
                    		ffs_VolumeV1SetDataOffsetInActiveList(header->file_data.file_id, read_pos);
                    	#endif /* FFS_READ_CACHE_ENABLE */

							++(filedata_journal_count);
							}
					}
				}
			}
			break;

			case FFS_JTYPE_COMPACT_FILE_DATA:
			{
				if (ffs_VerifyVolumeV1Checksum(header) == FALSE)
				{
					FFS_LOG(("ffs_getVolumeV2RequiredSpace() - Checksum failure"));
					corrupt_length	= TRUE;
				}
				else
				{
					if(first_file_jour_found == TRUE)
					{
                        #ifdef FFS_READ_CACHE_ENABLE
						if(FFS_ERR_OK == ffs_VolumeV1FindFileFromActiveList(last_read_file_id, NULL, &file_Info, &tag_found))
                        #endif /* FFS_READ_CACHE_ENABLE */
                        {
                    #ifdef FFS_READ_CACHE_ENABLE
							ffs_VolumeV1SetDataOffsetInActiveList(last_read_file_id, read_pos);
                    #endif /* FFS_READ_CACHE_ENABLE */
                        	++(compactfiledata_journal_count);
						}
					}
				}
			}
			break;

			default:
			{
				FFS_LOG(("ffs_getVolumeV2RequiredSpace() DEFAULT-NEVER HAPPENS, J_type %d", header->journal_type));
				break;	 /* Never happens */
			}
		}

		if(corrupt_length == TRUE)
		{
			FFS_LOG(("ffs_getVolumeV2RequiredSpace() journal corrupted type %d", header->journal_type));

			/* Scan forward until a verifiable journal is found. */
			read_pos += FFS_DATA_ALIGNMENT;

			if(ffs_ScanForVolumeV1NextJournal(&read_pos) != FFS_ERR_OK)
			{
				ffs_SetJournalReadPosition(read_pos);
				FFS_LOG(("ffs_getVolumeV2RequiredSpace() - Found another volume journal at Pos %d", read_pos));
				break;
			}
			ffs_SetJournalReadPosition(read_pos);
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
	}while(length);

	/* Set the consolidation requirements */
	ffs_AddConsolidationRequirement(space_required);

	diff_in_file_journal 		= FFS_BARE_SIZEOF_FILE_HEADER - FFS_VOLUME_V1_BARE_SIZEOF_FILE_HEADER;
	diff_in_filedata_journal		= FFS_BARE_SIZEOF_FILE_DATA_HEADER - FFS_VOLUME_V1_BARE_SIZEOF_FILE_DATA_HEADER;
	diff_in_compactdatafile_journal		= FFS_BARE_SIZEOF_COMPACT_FILE_DATA_HEADER - FFS_VOLUME_V1_BARE_SIZEOF_COMPACT_FILE_DATA_HEADER;
	space_occupied	= space_required;

	/* Calculate the space required */
	space_required 	= space_required + (file_journal_count * diff_in_file_journal) + (filedata_journal_count * diff_in_filedata_journal) + (compactfiledata_journal_count * diff_in_compactdatafile_journal);

	/* Erase unused area */
	ffs_EraseFlashFromPosition(ffs_GetJournalReadPosition() + ffs_GetBytesToNextSector(ffs_GetJournalReadPosition()));


    if(space_occupied > ffs_GetFFSVolumeSize())
    {
        FFS_LOG(("ffs_getVolumeV2RequiredSpace() suspicious : Space occupied is > FFS Volume size"));
    }

	FFS_LOG(("ffs_getVolumeV2RequiredSpace() space_occupied %d, space_required %d, %d %d %d, %d %d %d, %d",
					space_occupied,
					space_required,
					file_journal_count,
					filedata_journal_count,
					compactfiledata_journal_count,
					diff_in_file_journal, diff_in_filedata_journal, diff_in_compactdatafile_journal,
					corrupt_length));

	return space_required;
}

/****************************************************************************
 *
 *  Function Name : ffs_EraseFlashFromPosition
 *  Description   : Erase the flash from given position to end
 *
 *  Arguments In  : Position - offset from the sector start
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
void ffs_EraseFlashFromPosition(ULONG position)
{
	ULONG bytes_remaining	= 0;
	ULONG byte_length		= 0;
	UBYTE *address			= NULL;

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
				ULONG		authorisation;
				HDI_STATUS	status;

				status = HDIGetFlashAuthorisation(&authorisation);

				if (status != OK)
				{
					break;
				}

				FFS_LOG(("ffs_getVolumeV2RequiredSpace() - Non-FF data found at 0x%08X in unused sector. Erasing sector", ffs_GetSectorBaseAddress(address)));

				/* Non-FF data found.  Erase this sector. */
				status = HDIEraseSector(ffs_GetSectorBaseAddress(address), authorisation);
				break;
			}
			address++;
		}
		position	+= byte_length;
		byte_length = ffs_GetBytesToNextSector(position);
	}
}

/****************************************************************************
 *
 *  Function Name : ffs_GetVolumeV1JournalLength
 *  Description   : Determines the byte length of a journal.
 *
 *  Arguments In  : header	Pointer to the journal header structure.
 *
 *  Modifies      :
 *
 *  Returns       : Byte length of the journal.
 *
 ******************************************************************************/
ULONG ffs_GetVolumeV1JournalLength(const FFS_VOLUME_V1_JOURNAL *header)
{
    static const UBYTE ff_header_comparison[6] = {0xff,0xff,0xff,0xff,0xff,0xff};
    ULONG length;

    switch (header->journal_type)
    {
    	case FFS_JTYPE_DELETED_FILE:
        	length = FFS_VOLUME_V1_BARE_SIZEOF_FILE_HEADER + header->file.filename_length;
        break;

    	case FFS_JTYPE_VOLUME:
        	length = FFS_VOLUME_V1_BARE_SIZEOF_VOLUME_HEADER;
        break;

    	case FFS_JTYPE_FILE_DATA:
        	length = FFS_VOLUME_V1_BARE_SIZEOF_FILE_DATA_HEADER + header->file_data.data_length;
        break;

    	case FFS_JTYPE_COMPACT_FILE_DATA:
        	length = FFS_VOLUME_V1_BARE_SIZEOF_COMPACT_FILE_DATA_HEADER + header->compact_file_data.data_length;
        break;

    	case FFS_JTYPE_PADDING_1BYTE:
        	length = 1;
        break;

    	case FFS_JTYPE_PADDING_MULTIBYTE:
        	length = 2 + header->padding_multibyte.length;
        break;

    	case FFS_JTYPE_FILE:
    	{
	        /* Check if this journal really exists as it matches 0xFF!!! */
	        if (memcmp(header, ff_header_comparison, sizeof(ff_header_comparison)) != 0)
	        {
	            length = FFS_VOLUME_V1_BARE_SIZEOF_FILE_HEADER + header->file.filename_length;
	        }
	        else
	        {
	            /* End of journal area */
	            length = 0;
	        }
		}
        break;

    	default: /* Unknown journal type!!! */
        	length = FFS_UNKNOWN_JOURNAL_TYPE_LENGTH;
        	FFS_LOG(("ffs_GetVolumeV1JournalLength() FFS_UNKNOWN_JOURNAL_TYPE %d", header->journal_type));
        break;
    }
    return length;
}

/****************************************************************************
 *
 *  Function Name : ffs_VerifyVolumeV1Checksum
 *  Description   : Verifies the checksum in the specified journal is
 *                  correct.  Not all journals have checksums, so if a journal
 *                  without a checksum is verified by this function it shall
 *                  always return TRUE.
 *
 *  Arguments In  : header      Pointer to the FFS journal
 *
 *  Modifies      :
 *
 *  Returns       : TRUE if the checksum is correct.
 *                  FALSE if the checksum is incorrect.
 *
 ******************************************************************************/
BOOLEAN ffs_VerifyVolumeV1Checksum(FFS_VOLUME_V1_JOURNAL *header)
{
    BOOLEAN	ret = FALSE;
   	ULONG 	length;

    switch (header->journal_type)
	{
	    case FFS_JTYPE_DELETED_FILE:
	    case FFS_JTYPE_FILE:
	    {
		    if ((header->file.checksum & 0x80) == 0x80)   /* MSB set? */
		    {
		        ret = FALSE;
		    }
		    else
		    {
		        length = (&header->file.filename[0] - (UBYTE*)&header->file.file_id) + header->file.filename_length;

		        if (ffs_CalcVolumeV1Checksum(&header->file.file_id, length, 0, 0) == header->file.checksum)
		        {
		            ret = TRUE;
		        }
		        else
		        {
		            ret = FALSE;
		        }
		    }
		}
	    break;

	    case FFS_JTYPE_FILE_DATA:
	    {
		    if ((header->file_data.checksum & 0x80) == 0x80)   /* MSB set? */
		    {
		        ret = FALSE;
		    }
		    else
		    {
		        length = (&header->file_data.data[0] - (UBYTE*)&header->file_data.file_id) + header->file_data.data_length;

		        if (ffs_CalcVolumeV1Checksum(&header->file_data.file_id, length, 0, 0) == header->file_data.checksum)
		        {
		            ret = TRUE;
		        }
		        else
		        {
		            ret = FALSE;
		        }
		    }
		}
	    break;

	    case FFS_JTYPE_COMPACT_FILE_DATA:
	    {
		    if ((header->compact_file_data.checksum & 0x80) == 0x80)   /* MSB set? */
		    {
		        ret = FALSE;
		    }
		    else
		    {
		        length = (&header->compact_file_data.data[0] - (UBYTE*)&header->compact_file_data.relative_offset) + header->compact_file_data.data_length;

		        if (ffs_CalcVolumeV1Checksum(&header->compact_file_data.relative_offset, length, 0, 0) == header->compact_file_data.checksum)
		        {
		            ret = TRUE;
		        }
		        else
		        {
		            ret = FALSE;
		        }
		    }
		}
	    break;

	    default:
	        ret = TRUE;
	    break;
	}
    return ret;
}

/****************************************************************************
 *
 *  Function Name : ffs_GetMinVolumeV1JournalLength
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
ULONG ffs_GetMinVolumeV1JournalLength(FFS_VOLUME_V1_JOURNAL *header)
{
    ULONG length;

    switch (header->journal_type)
    {
    	case FFS_JTYPE_FILE:
    	case FFS_JTYPE_DELETED_FILE:
        	length = (ULONG)(FFS_VOLUME_V1_BARE_SIZEOF_FILE_HEADER + 2);
        break;

    	case FFS_JTYPE_VOLUME:
        	length = FFS_VOLUME_V1_BARE_SIZEOF_VOLUME_HEADER;
        break;

    	case FFS_JTYPE_FILE_DATA:
        	length = (ULONG)(FFS_VOLUME_V1_BARE_SIZEOF_FILE_DATA_HEADER + 1);
        break;

    	case FFS_JTYPE_COMPACT_FILE_DATA:
        	length = (ULONG)(FFS_VOLUME_V1_BARE_SIZEOF_COMPACT_FILE_DATA_HEADER + 1);
        break;

    	case FFS_JTYPE_PADDING_1BYTE:
        	length = FFS_VOLUME_V1_BARE_SIZEOF_PADDING_1BYTE_HEADER;
        break;

    	case FFS_JTYPE_PADDING_MULTIBYTE:
        	length = FFS_VOLUME_V1_BARE_SIZEOF_PADDING_MULTIBYTE_HEADER;
        break;

    	default: /* Unknown journal type!!! */
        	length = 0;
        	FFS_LOG(("ffs_GetMinVolumeV1JournalLength() FFS_UNKNOWN_JOURNAL_TYPE %d", header->journal_type));
        break;
    }
    return length;
}

/****************************************************************************
 *
 *  Function Name : ffs_ReadVolumeV1Journal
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
FFS_VOLUME_V1_JOURNAL *ffs_ReadVolumeV1Journal(BOOLEAN first)
{
    BOOLEAN         corrupt_length              = FALSE,
                    skipped_corrupt_journal     = FALSE;
	ULONG			length						= 0,
					read_pos					= 0;
	LONG 			temp_offset;
	ULONG 			reserved_consolidation_position_start;

	FFS_VOLUME_V1_JOURNAL *header	= NULL;

	/* Rewind read position to first journal */
	if(first == TRUE)
	{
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
        	FFS_LOG(("ffs_ReadVolumeV1Journal() Read position(%d) >= consolidation(%d)",
        					read_pos, reserved_consolidation_position_start));
            header = NULL;
            break;
        }

		/* Get a physical address for this position */
		header = (FFS_VOLUME_V1_JOURNAL *)ffs_MapVolumePositionToAddress(read_pos);

		/* Check this read position is valid. */
		if (header == NULL)
		{
			FFS_LOG(("ffs_ReadVolumeV1Journal() Invalid Header"));
			break;
		}

#ifdef FFS_DEBUG
		if (((read_pos % FFS_DATA_ALIGNMENT) != 0)
			&& (header->journal_type != (UBYTE)FFS_JTYPE_PADDING_1BYTE)
			&& (header->journal_type != (UBYTE)FFS_JTYPE_PADDING_MULTIBYTE))
		{
			FFS_LOG(("ffs_ReadVolumeV1Journal() detected unaligned journal in flash (offset %d)", read_pos));
		}
#endif /* FFS_DEBUG */

		/* Check this read position is not too close to a non-contiguous
		 * sector boundary. */
		if (ffs_GetBytesToNextSectorWrap(read_pos) < ffs_GetMinVolumeV1JournalLength(header))
		{
			FFS_LOG(("ffs_ReadVolumeV1Journal() Invalid Header, read_pos %d, SizeUp2NxtWrap %d", ffs_GetBytesToNextSectorWrap(read_pos)));
			header = NULL;
			continue;
		}

		/* Determine the overall length of this journal */
		length = ffs_GetVolumeV1JournalLength(header);

		/* End of journal area */
		if (length == 0)
		{
			FFS_LOG(("ffs_ReadVolumeV1Journal() End of journal"));
			header = NULL;
			break;
		}

		/* Unknown journal? */
		if(length == FFS_UNKNOWN_JOURNAL_TYPE_LENGTH)
		{
			/* Scan forward byte by byte until a verifiable journal is found. */
			read_pos += FFS_DATA_ALIGNMENT;

			if(ffs_ScanForVolumeV1NextJournal(&read_pos) != FFS_ERR_OK)
			{
				ffs_SetJournalReadPosition(read_pos);
				FFS_LOG(("ffs_ReadVolumeV1Journal() - Found another volume journal at Pos %d", read_pos));
				break;
			}
			ffs_SetJournalReadPosition(read_pos);
			skipped_corrupt_journal = TRUE;
			continue;
		}

		/* Check for corrupt journals.	This happens when a power failure
		 * occurs during the writing of the journal header for the types
		 * File, Deleted File, File Data and Compact File Data journals. */
		corrupt_length = FALSE;
		switch (header->journal_type)
		{
			case FFS_JTYPE_VOLUME:
			{
				v1_gf_last_read_data_offset = 0;
			}
			break;

			case FFS_JTYPE_FILE:
			{
				/* If the checksum does not verify, skip this file. */
				if (ffs_VerifyVolumeV1Checksum(header) == FALSE)
				{
					corrupt_length			= TRUE;
					skipped_corrupt_journal = TRUE;
					length = FFS_VOLUME_V1_BARE_SIZEOF_FILE_HEADER;

					FFS_LOG(("ffs_ReadVolumeV1Journal() - Checksum failure for the journal %d", header->file.file_id));
				}
				v1_gf_last_read_file_id		= header->file.file_id;
				v1_gf_last_read_data_offset	= 0;
			}
			break;

			case FFS_JTYPE_DELETED_FILE:
			{
				if (header->file.filename_length == 0xFFFF)
				{
					length					= FFS_VOLUME_V1_BARE_SIZEOF_FILE_HEADER;
					corrupt_length			= TRUE;
					skipped_corrupt_journal = TRUE;
				}
	            /* Remember the last read file_id, used for compact file data
	             * journals following this file journal. */
	            v1_gf_last_read_file_id		= header->file.file_id;
	            v1_gf_last_read_data_offset	= 0;
			}
			break;

			case FFS_JTYPE_FILE_DATA:
			{
				if (ffs_VerifyVolumeV1Checksum(header) == FALSE)
				{
					length					= FFS_VOLUME_V1_BARE_SIZEOF_FILE_DATA_HEADER;
					corrupt_length			= TRUE;
					skipped_corrupt_journal = TRUE;

					FFS_LOG(("ffs_ReadVolumeV1Journal() - Checksum failure for the journal %d", header->file.file_id));
				}

	            /* Remember the last read file_id, used for compact file data
	             * journals following this file data journal. */
	            v1_gf_last_read_file_id		= header->file_data.file_id;
	            v1_gf_last_read_data_offset	= header->file_data.offset + header->file_data.data_length;
			}
			break;

			case FFS_JTYPE_COMPACT_FILE_DATA:
			{
				if (ffs_VerifyVolumeV1Checksum(header) == FALSE)
				{
					length					= FFS_VOLUME_V1_BARE_SIZEOF_COMPACT_FILE_DATA_HEADER;
					corrupt_length			= TRUE;
					skipped_corrupt_journal = TRUE;

					FFS_LOG(("ffs_ReadVolumeV1Journal() - Checksum failure for the journal"));
				}

	            if (header->compact_file_data.relative_offset >= 0)
	            {
	                temp_offset = (LONG)header->compact_file_data.relative_offset;
	                v1_gf_last_read_data_offset += (ULONG)temp_offset;
	            }
	            else
	            {
	                /* To avoid LINT warnings on the variable types, a temporary
	                 * is used and a negative is made a positive before the
	                 * subtraction. */
	                temp_offset = (LONG)(header->compact_file_data.relative_offset * -1);
	                v1_gf_last_read_data_offset -= (ULONG)temp_offset;
	            }
	            v1_gf_last_read_data_offset += header->compact_file_data.data_length;
			}
			break;

			default:
			{
				FFS_LOG(("ffs_ReadVolumeV1Journal() - default it shd not happen, %d", header->journal_type));
				break;	 /* Never happens */
			}
		}

		if(corrupt_length == TRUE)
		{
			/* Scan forward until a verifiable journal is found. */
			read_pos += FFS_DATA_ALIGNMENT;

			if(ffs_ScanForVolumeV1NextJournal(&read_pos) != FFS_ERR_OK)
			{
				ffs_SetJournalReadPosition(read_pos);
				FFS_LOG(("ffs_ReadVolumeV1Journal() - Found another volume journal at Pos %d", read_pos));
				break;
			}
			ffs_SetJournalReadPosition(read_pos);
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
	return header;
}

/****************************************************************************
 *
 *  Function Name : ffs_GetVolumev1FileSize
 *  Description   : Gets the file size from the provided file_id.
 *
 *  Arguments In  : file_id     File identifier.
 *
 *  Modifies      : file_size   Receives the size of the file.
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_PARAMETER - Invalid parameter
 *                  FFS_ERR_FILE_NOT_FOUND - file_id is not found in FFS volume
 *
 ******************************************************************************/
FFS_ERROR ffs_GetVolumev1FileSize(const USHORT file_id, ULONG *file_size)
{
    FFS_ERROR       		ret = FFS_ERR_FILE_NOT_FOUND;
    FFS_VOLUME_V1_JOURNAL	*header = NULL;

    if (file_size != 0)
    {
        /* Read the first journal */
        header = ffs_ReadVolumeV1Journal(TRUE);
        while (header != NULL)
        {
            /* Is this a file header? */
            if (header->journal_type == (UBYTE)FFS_JTYPE_FILE)
            {
                /* Matching file_id? */
                if (file_id == header->file.file_id)
                {
                    /* Checksum checks out? */
                    if (ffs_VerifyVolumeV1Checksum(header) == TRUE)
                    {
                        /* Store the file size */
                        *file_size = header->file.file_length;
                        ret = FFS_ERR_OK;
                        break;  /* Finished */
                    }
                }
            }
            /* Read the next journal */
            header = ffs_ReadVolumeV1Journal(FALSE);
        }
    }
    else
    {
        ret = FFS_ERR_PARAMETER;
    }
    return ret;
}

/****************************************************************************
 *
 *  Function Name : ffs_ReadVolumeV1File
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
FFS_ERROR ffs_ReadVolumeV1File(const USHORT file_id, const ULONG offset, UBYTE *data, const ULONG length)
{
    FFS_ERROR	ret				= FFS_ERR_OK;
    ULONG       file_size		= 0;
#ifndef FFS_READ_CACHE_ENABLE
	ULONG       cache_read_pos	= 0;
#endif

#ifdef FFS_READ_CACHE_ENABLE
	FFS_VOLUME_V1_ACTIVE_FILES_RAM_LIST	file_Info = {0};
	MEMORY_TAG							tag_found = NULL;
#endif /*FFS_READ_CACHE_ENABLE*/

    FFS_LOG(("ffs_ReadVolumeV1File() file_id=%d, offset=%u, data=0x%08x, length=%u", file_id, offset, data, length));

    if ((file_id != 0) && (data != 0) && (length != 0))
    {
#ifdef FFS_READ_CACHE_ENABLE
		/* Will refer only RAM list and returns the information required.Dont access the flash */

		ret = ffs_VolumeV1FindFileFromActiveList(file_id, (UBYTE*)"", &file_Info, &tag_found);
		if((ret == FFS_ERR_OK) && (tag_found != NULL))
		{
			if (file_Info.offset.first_data_journal_offset != FFS_VOLUME_V1_INVALID_FIRST_DATA_JOURNAL_OFFSET)
			{
				/* The read_ptr will not point to EOF journal as that of the case of calling ffs_GetFileSize(), so set the read ptr directly/explicitly*/
				ffs_SetJournalReadPosition(file_Info.offset.first_data_journal_offset);
				file_size = file_Info.file_journal.file_length;

				/*Since only refer RAM copy, update the varriables here which are all updated inside ffs_ReadJournal() while call ffs_GetFileSize() */
				v1_gf_last_read_file_id		= file_Info.file_journal.file_id;
				v1_gf_last_read_data_offset	= 0;

				FFS_LOG(("ffs_ReadVolumeV1File() file_size[%u] offset[%u] first_data_journal_offset[%u], %d",
												file_size,
												offset,
												file_Info.offset.first_data_journal_offset,
												file_Info.file_journal.file_id));
			}
			else
			{
				FFS_LOG(("ffs_ReadVolumeV1File() file_size[%u] offset[%u] first_data_journal_offset[%u]",
												file_size,
												offset,
												file_Info.offset.first_data_journal_offset));
				ret = FFS_ERR_END_OF_FILE;
			}
		}
#else
    	cache_read_pos = ffs_GetJournalReadPosition();
        ret = ffs_GetVolumev1FileSize(file_id, &file_size);
        ffs_SetJournalReadPosition(cache_read_pos);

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

                FFS_VOLUME_V1_JOURNAL *header = NULL;
                v1_gfile_data_read = 0;
                /* Clear the user data buffer to FFh as this is the default
                 * data value if no journals cover the requested buffer. */
                (void)memset(data, 0xFF, length);

                header = ffs_ReadVolumeV1Journal(FALSE);
				while (header != NULL)
                {
                    switch (header->journal_type)
                    {
                    	case FFS_JTYPE_FILE_DATA:
                    	{
                        	/* Matching file_id? */
                        	if (header->file_data.file_id == file_id)
	                        {
	                            /* Does this journal overlap the user buffer range? */
	                            if ((header->file_data.offset < (offset + length))
	                                && ((header->file_data.offset + header->file_data.data_length) > offset))
	                            {
	                                ULONG	source_data_offset, dest_data_offset;
	                                USHORT	copy_bytes;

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
	                                if((dest_data_offset+copy_bytes) > v1_gfile_data_read)
	                                {
	                                    v1_gfile_data_read = (dest_data_offset+copy_bytes);
	                                }
	                            }
	                            v1_gf_last_read_file_id = header->file_data.file_id;
	                        }
						}
                    	break;

                    	case FFS_JTYPE_COMPACT_FILE_DATA:
	                    {
	                        /* Matching file_id? */
	                        if (v1_gf_last_read_file_id == file_id)
	                        {
	                            ULONG cfd_offset = v1_gf_last_read_data_offset - header->compact_file_data.data_length;
	                            FFS_LOG(("v1_gf_last_read_file_id == file_id"));

	                            FFS_LOG(("v1_gf_last_read_data_offset[%u] compact_file_data_length[%u]", v1_gf_last_read_data_offset, header->compact_file_data.data_length));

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
	                                if((dest_data_offset+copy_bytes) > v1_gfile_data_read)
	                                {
	                                    v1_gfile_data_read = (dest_data_offset+copy_bytes);
	                                }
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
                    header = ffs_ReadVolumeV1Journal(FALSE);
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
        FFS_LOG(("ffs_ReadVolumeV1File() FFS_ERR_PARAMETER"));
        ret = FFS_ERR_PARAMETER;
    }
    return ret;
}

/****************************************************************************
 *
 *  Function Name : ffs_RemapVolumeV1ToVolumeV2
 *  Description   : Remap the journal content from the old structure with respect to the new structure
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FILE - Corrupt file.
 *                  FFS_ERR_FILE_NOT_FOUND - File does not exist.
 *                  FFS_ERR_PARAMETER - Invalid parameter passed in.
 *
 ******************************************************************************/
FFS_ERROR ffs_RemapVolumeV1ToVolumeV2(void)
{
    FFS_ERROR	ret = FFS_ERR_FLASH_FAILED;
    USHORT		buffer_length;
    /* This variable was added to ffs_WriteFileJournal as it require if FFS_READ_CACHE_ENABLE defined*/
    ULONG   	header_position = 0;

    /* file name ram buffer used to copy file journel file name from flash
     * to move the file journel during consolidation, this is done
     * becuase we are having restriction that during flash write we
     * can not read data from flash.
     */
    static UBYTE temp_filename[FFS_MAX_FILENAME_LENGTH] = {0};

    UBYTE *buffer = ffs_GetWorkingBuffer(&buffer_length);

    if ((buffer != NULL) && (buffer_length > 0))
    {
        FFS_VOLUME_V1_JOURNAL	*old_volume				= NULL;
        FFS_VOLUME_JOURNAL		new_volume				= {0};
        FLASH_FILE_DESCP 		*flash_desc				= ffs_GetFlashDescriptor();
        USHORT					old_base_flash_sector	= 0;
        USHORT 					new_base_flash_sector	= 0;

        /* Is a consolidation needed?
         * Check if there have been any new journals written since the last
         * consolidation process occurred.  This is known by the volume journal
         * consolidation_position which holds the journal write position after
         * the volume was consolidated. */
        old_volume = ffs_ReadVolumeV1Journal(TRUE);

        if(NULL == old_volume)
        {
            FFS_LOG(("ffs_RemapVolumeV1ToVolumeV2() - SUSPICIOUS - NO VOLUME JOURNAL Found"));
            return FFS_ERR_END_OF_FILE;
        }

        /* Save the old volume configuration for switching later */
        old_base_flash_sector = ffs_GetFFSVolumeBaseFlashSector();

        /* Calc the new volume sector index */
        new_base_flash_sector = (old_base_flash_sector + flash_desc->sectors - ffs_GetConsolidatedSectorsCount()) % flash_desc->sectors;

		FFS_LOG(("ffs_RemapVolumeV1ToVolumeV2() - old_base %d, new_base %d, consolidated %d",
										old_base_flash_sector,
										new_base_flash_sector,
										ffs_GetConsolidatedSectorsCount()));

        /* Set the virtual flash mapping to the new sector */
        ffs_SetFFSVolumeBaseFlashSector(new_base_flash_sector);

        /* Reset the write position to start of FFS volume */
        ffs_SetJournalWritePosition(0);

        /* Initialise the FFS volume by writing a volume journal */
        new_volume.journal_type = (UBYTE)FFS_JTYPE_VOLUME;
        (void)memcpy(new_volume.signature, FFS_SIGNATURE, FFS_SIGNATURE_LENGTH);
        new_volume.version					= FFS_VOLUME_VERSION;
        new_volume.generation_number		= 0;
        new_volume.size						= ffs_GetFFSVolumeSize();
        new_volume.consolidation_position	= 0xFFFFFFFF; /* Not set */
        new_volume.validated				= 0xFF;       /* Not set */

        ret = ffs_WriteJournal((FFS_JOURNAL*)&new_volume, 0);

        if(ret == FFS_ERR_OK)
        {
            FFS_VOLUME_V1_JOURNAL	*old_file_journal 			= NULL;
            FFS_JOURNAL 			temp_file_journal 			= {0xFF};
            FFS_JOURNAL 			journal						= {0xFF};    /* For new writes */
            const ULONG 			smallest_compact_file_data	= FFS_BARE_SIZEOF_COMPACT_FILE_DATA_HEADER + 1;

            ffs_SetFFSVolumeBaseFlashSector(old_base_flash_sector);

            /* Read the first journal after the volume journal. */
            old_file_journal = ffs_ReadVolumeV1Journal(FALSE);
            while ((old_file_journal != NULL) && (ret == FFS_ERR_OK))
            {
                if ((old_file_journal->journal_type == (UBYTE)FFS_JTYPE_FILE) && \
                	(ffs_VerifyVolumeV1Checksum(old_file_journal) == TRUE))
                {
                    ULONG	last_journal_read_position	= 0;
                    BOOLEAN	file_is_corrupt				= FALSE;

                    /* Store the journal read position so it can be restored
                     * later on. */
                    last_journal_read_position = ffs_GetJournalReadPosition();

                    /* Write the new file journal to new volume version area */
                    ffs_SetFFSVolumeBaseFlashSector(new_base_flash_sector);
					temp_file_journal.file.journal_type		= old_file_journal->file.journal_type;
					temp_file_journal.file.file_id			= old_file_journal->file.file_id;
					temp_file_journal.file.file_length		= old_file_journal->file.file_length;
					temp_file_journal.file.filename_length	= old_file_journal->file.filename_length;

					temp_file_journal.file.checksum = ffs_CalcChecksum(&temp_file_journal.file.file_id,
																		(UBYTE*)&temp_file_journal.file.filename[0] - (UBYTE*)&temp_file_journal.file.file_id,
																		old_file_journal->file.filename,
																		old_file_journal->file.filename_length);
                    /* copy the filename from flash to ram buffer */
                    memcpy(temp_filename, old_file_journal->file.filename, old_file_journal->file.filename_length);

					FFS_LOG(("ffs_RemapVolumeV1ToVolumeV2() - name %s, len %d, f_len %d, pos %d",
							temp_filename,
							old_file_journal->file.filename_length,
							old_file_journal->file.file_length,
							ffs_GetJournalWritePosition()));

                    ret = ffs_WriteFileJournal(&temp_file_journal, temp_filename, &header_position);

                    if (ret == FFS_ERR_OK)
                    {
                        ULONG file_length_remaining;
                        ULONG this_offset = 0;  /* The offset for this next
                                                 * write operation. */
                        ULONG this_length;      /* The length for this next
                                                 * write operation. */

                        file_length_remaining = old_file_journal->file.file_length;

						/* CQ ULive01272987 */
#ifdef FFS_READ_CACHE_ENABLE
						if(FFS_ERR_END_OF_FILE == ffs_VolumeV1IsThisFileHasDataJournal(old_file_journal->file.file_id))
						{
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
                                journal.file_data.file_id		= old_file_journal->file.file_id;
                                journal.file_data.offset		= this_offset;
                                journal.file_data.data_length	= (USHORT)next_file_data_write_length;

                                /* Remember where to write the checksum byte after all writes */
                                checksum_position = ffs_GetJournalWritePosition() + ((UBYTE*)&journal.file_data.checksum - (UBYTE*)&journal.file_data);
                            }
                            else
                            {
                                journal.journal_type = (UBYTE)FFS_JTYPE_COMPACT_FILE_DATA;

                                /* Not set until entire journal is written */
                                journal.compact_file_data.checksum			= FFS_INVALID_CHECKSUM;
                                journal.compact_file_data.relative_offset	= 0;
                                journal.compact_file_data.data_length		= (UBYTE)next_file_data_write_length;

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

								/* Clear the user data buffer to FFh as this is the default
								 * data value if no journals cover the requested buffer. */
								(void)memset(buffer, 0xFF, this_length);

                                ret = ffs_ReadVolumeV1File(old_file_journal->file.file_id, this_offset, buffer, this_length);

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
                                	FFS_LOG(("ffs_RemapVolumeV1ToVolumeV2() ret %d", ret));
                                    break;
                                }

                                if (ret == FFS_ERR_FILE)
                                {
                                	FFS_LOG(("ffs_RemapVolumeV1ToVolumeV2() FFS_ERR_FILE"));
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
                                ULONG	checksum,
                                		check_length;

                                /* Calculate and write the checksum byte */
                                if (journal_header_length == (ULONG)FFS_BARE_SIZEOF_FILE_DATA_HEADER)
                                {
                                    check_length = ((UBYTE*)&journal.file_data.data[0] - (UBYTE*)&journal.file_data.file_id);

                                    /* File data journal */
                                    checksum = ffs_CalcChecksum(&journal.file_data.file_id, check_length,
                                    							written_data_p, journal.file_data.data_length);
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
                                        checksum = 0xFFFFFFFF;   /* invalid checksum */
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
                    	FFS_LOG(("ffs_RemapVolumeV1ToVolumeV2() Write error ret %d", ret));
                        /* Write error */
                        break;
                    }

                    if (ret == FFS_ERR_OK)
                    {
                        /* Before resuming consolidation on the next file
                         * the journal read position must be restored to
                         * just after the old file journal. */
                        FFS_LOG(("ffs_RemapVolumeV1ToVolumeV2() Restoring Old base_sector %d, read_pos %d",
                        				old_base_flash_sector,
                        				last_journal_read_position));

                        ffs_SetFFSVolumeBaseFlashSector(old_base_flash_sector);
                        ffs_SetJournalReadPosition(last_journal_read_position);
                    }
                }

                if (ret == FFS_ERR_OK)
                {
                    old_file_journal = ffs_ReadVolumeV1Journal(FALSE);
                }
            }

            /* Volume finalisation */
            if (ret == FFS_ERR_OK)
            {
                /* Write the final consolidation position and validated byte
                 * into the new volume journal. */
                ffs_SetFFSVolumeBaseFlashSector(new_base_flash_sector);
                new_volume.consolidation_position = ffs_GetJournalWritePosition();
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
                        status		= HDIGetFlashAuthorisation(&authorisation);
                        position	= ffs_GetJournalWritePosition();
                        bytes_to_next_sector = ffs_GetBytesToNextSector(position);
                        do
                        {
                            /* Get the position of the next flash sector */
                            position += bytes_to_next_sector;
                            address	= ffs_MapVolumePositionToAddress(position);
                            if (address == 0)
                            {
                                break;
                            }

							FFS_LOG(("ffs_getVolumeV2RequiredSpace() - Non-FF data found at 0x%08X in unused sector. Erasing sector", address));

                            /* Erase the sector */
                            status = HDIEraseSector(address, authorisation);

                            if (status != OK)
                            {
                                ffs_SetFlashDeviceFailureFlag();
                            }

                            bytes_to_next_sector = ffs_GetBytesToNextSector(position);
                        } while (bytes_to_next_sector > 0);
                    }
                }
            }
        }
        else
        {
            ret = FFS_ERR_FLASH_FAILED;
        }
        ffs_ReleaseWorkingBuffer(buffer);
    }
	FFS_LOG(("ffs_getVolumeV2RequiredSpace() - ret %d", ret));
    return ret;
}

/****************************************************************************
 *
 *  Function Name : FFS_IsVolumeVersionChanged
 *  Description   : find is the volume journal version in box is differed from code
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : TRUE/FALSE
 *
 ******************************************************************************/

BOOLEAN FFS_IsVolumeVersionChanged(void)
{
	BOOLEAN				is_vol_ver_changed = FALSE;
	USHORT 				i = 0;
	FLASH_FILE_DESCP	*flash_descp_p = NULL;

	if((flash_descp_p = ffs_GetFlashDescriptor()) != NULL)
	{
        USHORT				volume_count		= 0;
        ULONG 				volume_generation	= 0,
        					ffs_volume_size		= 0;
        FFS_VOLUME_JOURNAL	*volume				= NULL;

        ffs_volume_size = ffs_GetFFSVolumeSize();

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
                	is_vol_ver_changed = FALSE;
                	ffs_SetFFSVolumeBaseFlashSector(i);
					FFS_LOG(("FFS_IsVolumeVersionChanged() Already new version is updated, ix %d, address 0x%X",
											i,
											flash_descp_p->sector_table_p[i].start_sector));
					break;
                }
                else if ((memcmp(volume->signature, FFS_SIGNATURE, FFS_SIGNATURE_LENGTH) == 0)
                    && (volume->version == FFS_VOLUME_V1_VOLUME_VERSION)
                    && (volume->size == ffs_volume_size)
                    && (volume->validated == 0x00))
                {
                	is_vol_ver_changed = TRUE;

                	FFS_LOG(("FFS_IsVolumeVersionChanged() ix %d, box_version %d %d, new_version %d, address 0x%X",
                						i,
                						volume->version,
                						volume->generation_number,
                						FFS_VOLUME_VERSION,
                						flash_descp_p->sector_table_p[i].start_sector));

                    /* We found a valid volume payload. */
                    volume_count++;

                    /* If this is not the first volume found, check if this
                     * new found volume is newer.  This very rare occasion
                     * happens during a power failure during consolidation.
                     * 3 or more FFS volumes should never occur, but we handle
                     * this anyway. */
                    if ((volume_count == 1) || ((volume->generation_number - volume_generation) == 1))
                    {
                        volume_generation = volume->generation_number;

                        /* Set this sector as the volume base sector */
                        ffs_SetFFSVolumeBaseFlashSector(i);
                    }
                }
            }
        }
    }
	FFS_LOG(("FFS_IsVolumeVersionChanged() is_vol_ver_changed %d", is_vol_ver_changed));

    return is_vol_ver_changed;
}

/****************************************************************************
 *
 *  Function Name : ffs_CalcVolumeV1Checksum
 *  Description   : Calculates the checksum for the spcified data.
 *                  The data can be provided in up to two parts.  The second
 *                  payload is optional.
 *                  The checksum is calculated modulo 256 and after the
 *                  calculation the MSB is set to 0.  Effectively modulo 128.
 *
 *  Arguments In  : payload1    Pointer to the first payload.
 *                  length1     Byte length of payload 1.
 *                  payload2    Pointer to the second payload.
 *                  length2     Byte length of payload 2.
 *
 *  Modifies      :
 *
 *  Returns       : 8-bit checksum value with MSB set to 0.
 *
 ******************************************************************************/
UBYTE ffs_CalcVolumeV1Checksum(const void *payload1, const ULONG length1, const void *payload2, const ULONG length2)
{
    UBYTE checksum 	= 0;
    UBYTE *data		= NULL;
    ULONG i;

    /* Sum up the payload1 bytes */
    data = (UBYTE*)payload1;
    for (i = 0; i < length1; i++)
    {
        checksum += data[i];
    }

    /* Sum up the payload2 bytes */
    if (payload2 != 0)
    {
        data = (UBYTE*)payload2;
        for (i = 0; i < length2; i++)
        {
            checksum += data[i];
        }
    }

    /* We return the bit-inverse of the checksum value to ensure that a string
     * of 0 values is not checksumed to be 0. */
    checksum = ~checksum;

    /* Set MSB to 0 */
    checksum &= 0x7f;

    return checksum;
}

/****************************************************************************
 *
 *  Function Name : ffs_ScanForVolumeV1NextJournal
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
FFS_ERROR ffs_ScanForVolumeV1NextJournal(ULONG *read_pos)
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
    FFS_VOLUME_V1_JOURNAL *header;
    UBYTE *scan_address;
    BOOLEAN journal_found = FALSE;

    FFS_LOG(("ffs_ScanForVolumeV1NextJournal(read_pos=0x%08x, *read_pos=%d)", read_pos, *read_pos));

    /* Limit the scan to the volume size. */
    scan_limit = ffs_GetFFSVolumeSize() - scan_pos - 1;
    if (scan_limit > (ULONG)(FFS_VOLUME_V1_BARE_SIZEOF_FILE_DATA_HEADER + FFS_MAX_FILE_DATA_LENGTH))
    {
        scan_limit = FFS_VOLUME_V1_BARE_SIZEOF_FILE_DATA_HEADER + FFS_MAX_FILE_DATA_LENGTH;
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
            header = (FFS_VOLUME_V1_JOURNAL *)scan_address;

            /* Only care about verifiable journal types */
            switch (header->journal_type)
            {
            	case FFS_JTYPE_VOLUME:
            	{
	                if((memcmp(header->volume.signature, FFS_SIGNATURE, FFS_SIGNATURE_LENGTH) == 0)
	                    && (header->volume.size == ffs_GetFFSVolumeSize()))
	                 {
                        /* Set the next journal read position. */
                        *read_pos = scan_pos + i;

	                 	return FFS_ERR_END_OF_FILE;
	                 }
            	}
            	break;

                case FFS_JTYPE_FILE_DATA:
                case FFS_JTYPE_COMPACT_FILE_DATA:
                case FFS_JTYPE_FILE:

                    /* Each journal type has a minimum length it can support */
                    min_journal_length = ffs_GetMinVolumeV1JournalLength(header);

                    /* Is there enough data before the next sector wrap point
                     * to hold the minimum journal length? */
                    bytes2sectorwrap = ffs_GetBytesToNextSectorWrap(scan_pos + i);
                    if (min_journal_length <= bytes2sectorwrap)
                    {
                        /* Get the actual length */
                        length = ffs_GetVolumeV1JournalLength(header);

                        /* Is there enough data before the next sector wrap point
                         * to hold the actual journal length? */
                        if (length <= bytes2sectorwrap)
                        {
                            /* Verify the checksum is valid. */
                            if (ffs_VerifyVolumeV1Checksum(header) == TRUE)
                            {
                                /* Set the next journal read position. */
                                *read_pos = scan_pos + i;

                                journal_found = TRUE;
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
    FFS_LOG(("ffs_ScanForVolumeV1NextJournal *read_pos=%d", *read_pos));
    return FFS_ERR_OK;
}

/****************************************************************************
 *
 *  Function Name : ffs_volume1_CalcConsolidationRequirement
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
ULONG ffs_volume1_CalcConsolidationRequirement(const UBYTE *filename, const ULONG file_size)
{
    ULONG size_remaining = file_size;
    ULONG bytes				= 0;
    ULONG journal_size		= 0;
    ULONG this_data_length	= 0;

    /* Must have the file journal with filename payload, including NULL
     * terminator. */
    bytes = FFS_VOLUME_V1_BARE_SIZEOF_FILE_HEADER + strlen((const char *)filename) + 1;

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
            journal_size = (FFS_VOLUME_V1_BARE_SIZEOF_COMPACT_FILE_DATA_HEADER + this_data_length);
        }
        else
        {
            /* Must use a full size file data journal */
            journal_size = (FFS_VOLUME_V1_BARE_SIZEOF_FILE_DATA_HEADER + this_data_length);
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


#ifdef FFS_READ_CACHE_ENABLE
/****************************************************************************
 *
 *  Function Name : ffs_VolumeV1IsThisFileHasDataJournal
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
FFS_ERROR ffs_VolumeV1IsThisFileHasDataJournal(const USHORT file_id)
{
    FFS_ERROR 								ret 		= FFS_ERR_OK;
    FFS_VOLUME_V1_ACTIVE_FILES_RAM_LIST   	file_Info 	= {0};
    MEMORY_TAG                  			tag_found 	= NULL;

    /* Will refer only RAM list and returns the information required.Dont access the flash */
    ret = ffs_VolumeV1FindFileFromActiveList(file_id, (UBYTE*)"", &file_Info, &tag_found);

    if((ret == FFS_ERR_OK) && (tag_found != NULL))
    {
        if (file_Info.offset.first_data_journal_offset != FFS_VOLUME_V1_INVALID_FIRST_DATA_JOURNAL_OFFSET)
        {
			FFS_LOG(("ffs_VolumeV1IsThisFileHasDataJournal() : file id %d has DATA Journal offset 0x%x",
										file_id, file_Info.offset.first_data_journal_offset));
        }
        else
        {
            FFS_LOG(("ffs_IsThisFileHasDataJournal : FFS_ERR_END_OF_FILE - file_id %d don't have DATA JOURNAL", file_id));
            ret = FFS_ERR_END_OF_FILE;
        }
    }
    else
    {
    	FFS_LOG(("ffs_IsThisFileHasDataJournal : ret %d, tag_found %d", ret, tag_found));
    }
    return ret;
}

/****************************************************************************
 *
 *  Function Name : ffs_VolumeV1ActiveFileListLink
 *  Description   :  linking the new element (file journal) to the existing Active file List in RAM.
 *
 *
 *  Arguments In  : new_file_in     new node to be added to list.
 *                      new_tag_in          tag obtained on CMIMemoryRequest().
 *
 *  Modifies      : f_ffs_vol_v1_active_list_first_file_tag            if the list is empty.
 *                  f_ffs_vol_v1_active_list_last_file_tag               if the list contains more than one element atleast.
 *
 *  Returns       : OK          Success
 *                  NOT_OK     if failed while lock or unlock CMI memory.
 *
 ******************************************************************************/
STATUS ffs_VolumeV1ActiveFileListLink(FFS_VOLUME_V1_ACTIVE_FILES_RAM_LIST* new_file_in, MEMORY_TAG new_tag_in)
{
    FFS_VOLUME_V1_ACTIVE_FILES_RAM_LIST*  	last_file = NULL;
    STATUS                      			status = NOT_OK;
    MEMORY_TAG                  			tag = f_ffs_vol_v1_active_list_last_file_tag;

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
                f_ffs_vol_v1_active_list_last_file_tag = new_tag_in;
                FFS_LOG(("ffs_ActiveFileListLink New Element Linked successfully"));
             }
             else
             {
                status = NOT_OK; /* Failed to lock */
             }
        }
        else /* List was empty */
        {
            FFS_LOG(("ffs_ActiveFileListLink List Empty-New Element Linked, tag 0x%08X", new_tag_in));
            f_ffs_vol_v1_active_list_first_file_tag   = f_ffs_vol_v1_active_list_last_file_tag = new_tag_in;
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
 *  Function Name : ffs_VolumeV1AppendFileInActiveList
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
STATUS ffs_VolumeV1AppendFileInActiveList(const FFS_VOLUME_V1_FILE_JOURNAL* file_jour_in, const UBYTE *filename_in, const ULONG file_offset_in)
{
    FFS_VOLUME_V1_ACTIVE_FILES_RAM_LIST*	new_file = NULL;
    MEMORY_TAG                  			new_tag = NULL;
    STATUS                      			status = NOT_OK;

    if ((filename_in != NULL) && (filename_in[0] != '\0')
            && (file_jour_in != NULL)
            && ((strlen((const char*)filename_in) + 1) <= FFS_MAX_FILENAME_LENGTH))
    {
         FFS_LOG(("ffs_VolumeV1AppendFileInActiveList Enter filename[%s]", filename_in));

         status = CMIMemoryRequest(&new_tag, NO_DISCARD, sizeof(FFS_VOLUME_V1_ACTIVE_FILES_RAM_LIST));
         if (status == OK)
         {
             /* Now try to create and link object */
             status = CMIMemoryLock(new_tag, (void **)&new_file);
             if (status == OK)
             {
                 if (ffs_VolumeV1ActiveFileListLink(new_file, new_tag) == OK)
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
            memcpy(&new_file->file_journal, file_jour_in, sizeof(FFS_VOLUME_V1_FILE_JOURNAL));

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
            new_file->offset.first_data_journal_offset = FFS_VOLUME_V1_INVALID_FIRST_DATA_JOURNAL_OFFSET;
            CMIMemoryUnlock(new_tag);
            FFS_LOG(("ffs_VolumeV1AppendFileInActiveList New element added in active list"));
         }
    }
    FFS_LOG(("ffs_VolumeV1AppendFileInActiveList Completed status[%d]", status));
    return(status);
}

/****************************************************************************
 *
 *  Function Name : ffs_VolumeV1FindFileFromActiveList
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
FFS_ERROR ffs_VolumeV1FindFileFromActiveList(const USHORT file_id_in
                                  , const UBYTE* filename_in
                                  , FFS_VOLUME_V1_ACTIVE_FILES_RAM_LIST* file_info_out
                                  , MEMORY_TAG* tag_found_out)
{
    FFS_VOLUME_V1_ACTIVE_FILES_RAM_LIST*  file = NULL;
    STATUS                      status = OK;
    FFS_ERROR                   ret = FFS_ERR_OK;
    MEMORY_TAG                  next_tag = NULL;
    MEMORY_TAG                  tag = f_ffs_vol_v1_active_list_first_file_tag  ;
    BOOLEAN                     is_found = FALSE;

    FFS_LOG(("ffs_VolumeV1FindFileFromActiveList Enter"));

    /*List is empty, return immediately*/
    if (tag != NULL)
    {
        /* First priority is to search based on file_id, since it will take lesser time than strcmp() */
        if ((filename_in != NULL) && (filename_in[0] != '\0'))
        {
            if ((strlen((const char*)filename_in) + 1) <= FFS_MAX_FILENAME_LENGTH)
            {
                /* Search requested is based on file_name */
                FFS_LOG(("ffs_VolumeV1FindFileFromActiveList Search based on file_name[%s]", filename_in));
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
                                memcpy(file_info_out, file, (sizeof(FFS_VOLUME_V1_ACTIVE_FILES_RAM_LIST) - FFS_MAX_FILENAME_LENGTH));
                                strcpy((char*)file_info_out->file_journal.filename, (char*)file->file_journal.filename);
                                status = CMIMemoryUnlock(tag);
                                FFS_LOG(("ffs_VolumeV1FindFileFromActiveList Requested file identified"));
                                break;
                            }
                            else
                            {
                                FFS_LOG(("ffs_VolumeV1FindFileFromActiveList Bad input parameter"));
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
                        FFS_LOG(("ffs_VolumeV1FindFileFromActiveList Error while access CMI memory"));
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
            FFS_LOG(("ffs_VolumeV1FindFileFromActiveList() Search based on file_id %d, tag 0x%08X, status %d", file_id_in, tag, status));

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
                            memcpy(file_info_out, file, (sizeof(FFS_VOLUME_V1_ACTIVE_FILES_RAM_LIST) - FFS_MAX_FILENAME_LENGTH));
                            strcpy((char*)file_info_out->file_journal.filename, (char*)file->file_journal.filename);
                            status = CMIMemoryUnlock(tag);
                            break;
                        }
                        else
                        {
                            status = CMIMemoryUnlock(tag);
                            ret = FFS_ERR_PARAMETER;
                            FFS_LOG(("ffs_VolumeV1FindFileFromActiveList() Bad input parameter"));
                            break;
                        }
                    }
                    else
                    {
						FFS_LOG(("ffs_VolumeV1FindFileFromActiveList() file_id[%u], Req_file_id[%u]", file->file_journal.file_id, file_id_in));
                    }
                    next_tag = file->next_tag;
                    status = CMIMemoryUnlock(tag);
                    tag = next_tag;
                }
                else
                {
                    FFS_LOG(("ffs_VolumeV1FindFileFromActiveList Error while access CMI memory"));
                    status = NOT_OK;
                }
            }
        }

        if (is_found == FALSE)
        {
            if (ret != FFS_ERR_PARAMETER)
            {
                FFS_LOG(("ffs_VolumeV1FindFileFromActiveList Requested file not identified"));
                ret = FFS_ERR_FILE_NOT_FOUND;
            }
        }
    }
    else
    {
        FFS_LOG(("ffs_VolumeV1FindFileFromActiveList List is Empty, Abort search"));
        ret = FFS_ERR_FILE_NOT_FOUND;
    }
    FFS_LOG(("ffs_VolumeV1FindFileFromActiveList Exit-ret[%u]", ret));
    return ret;
}

/****************************************************************************
 *
 *  Function Name : ffs_VolumeV1FlushActiveList
 *  Description   : to delete all the elements in the active list and de-allocate the memory which was allocated during append.
 *
 *
 *  Arguments In  :  void
 *
 *
 *  Modifies      : f_ffs_vol_v1_active_list_first_file_tag        set null, to indicate list is empty.
 *                      f_ffs_vol_v1_active_list_last_file_tag       set null, to indicate list is empty.
 *
 *  Returns       : OK          Success
 *                  NOT_OK      failed while lock or unlock CMI memory.
 *
 *
 ******************************************************************************/
STATUS ffs_VolumeV1FlushActiveList(void)
{
    FFS_VOLUME_V1_ACTIVE_FILES_RAM_LIST*  file_info = NULL;
    MEMORY_TAG                  file_to_remove_tag = NULL;
    MEMORY_TAG                  tag = f_ffs_vol_v1_active_list_first_file_tag  ;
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
        f_ffs_vol_v1_active_list_first_file_tag   = f_ffs_vol_v1_active_list_last_file_tag = NULL;
        FFS_LOG(("ffs_ActiveFileList is Empty"));
    }
    FFS_LOG(("ffs_FlushActiveList Exit-status[%d]", status));
    return(status);
}

/****************************************************************************
 *
 *  Function Name : ffs_VolumeV1SetDataOffsetInActiveList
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
FFS_ERROR ffs_VolumeV1SetDataOffsetInActiveList(const USHORT file_id_in, ULONG data_offset_in)
{
    FFS_VOLUME_V1_ACTIVE_FILES_RAM_LIST   file_Info = {0};
    MEMORY_TAG                  tag_found = NULL;
    FFS_ERROR                   ret = FFS_ERR_OK;
    STATUS                      status = OK;
    FFS_VOLUME_V1_ACTIVE_FILES_RAM_LIST*  file_to_update = NULL;

    FFS_LOG(("ffs_SetDataOffsetInActiveList Enter file_id_in[%u] data_offset_in[%u]", file_id_in, data_offset_in));
    ret = ffs_VolumeV1FindFileFromActiveList(file_id_in, NULL, &file_Info, &tag_found);
    FFS_LOG(("tag_found[0x%X] first_data_jour_offset[0x%X]", tag_found, file_Info.offset.first_data_journal_offset));

    if((file_Info.offset.first_data_journal_offset == FFS_VOLUME_V1_INVALID_FIRST_DATA_JOURNAL_OFFSET)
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
#endif /*FFS_READ_CACHE_ENABLE*/

#endif /* FFS_CRC_ENABLED */

