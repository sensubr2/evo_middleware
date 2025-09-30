/*
	eblsecurefilemanager.c
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include "ebl.h"
#include "eblprivate.h"
#include "eblsecurefilemanager.h"

#ifdef EBL_USE_SECUREFILE_MANAGER
slim_bool EBLSecureFileManager_Register_SecureFileManager
		 (hEBLSecureFileManager in_securefilemanager, hEBL self)
{
	sEBL* iself;
	slim_bool ret;
	if (in_securefilemanager == slim_nil)
	{
		ret = slim_false;
	}
	else
	{
		iself = slim_handle_lock(self);
  		iself->fSecureFileManager = in_securefilemanager;
  		slim_handle_unlock(self);
		ret = slim_true;
	}
	return ret;
}



slim_int EBLSecureFileManager_checkFile(hEBL self, slim_char *in_filename)
{
	slim_int 		filehandle = -1;
	slim_int 		ret = -1;
	slim_int 		timestamp = -1;
	slim_int 		retval = EBL_BF_SECURE_FILE_OK;
	slim_int 		intValue = 0;
	slim_int 		checksum = 0xffffffff;
	slim_char* 		valueBuf;
	slim_handle		valueBufHandle;
	
	filehandle = slimFileOpenPeer(in_filename, SLIM_STREAM_READ);

	if (filehandle != -1)
	{	
		while (retval == EBL_BF_SECURE_FILE_OK)
		{			
			retval = EBLSecureFileManager_loadInt(filehandle, &intValue,
												  &checksum);
			if (retval == EBL_BF_SECURE_FILE_OK)
			{
				switch(intValue)
				{
					case EBL_BF_SECURE_FILE_TIMESTAMP_TAG:
					{
						/* read length of timestamp */
						retval = EBLSecureFileManager_loadInt(filehandle,
															  &intValue,
												  			  &checksum);
						/* read timestamp */
						if (retval == (slim_int)EBL_BF_SECURE_FILE_OK)
						{
							retval = EBLSecureFileManager_loadInt(filehandle,
																  &timestamp,
													  			  &checksum);
						}
						break;
					}
					case EBL_BF_SECURE_FILE_CHECKSUM_TAG:
					{
						/* load length of checksum */
						retval = EBLSecureFileManager_loadInt(filehandle,
															  &intValue, 0);
						if (retval == EBL_BF_SECURE_FILE_OK)
						{
							/* load checksum */
							retval = EBLSecureFileManager_loadInt(filehandle,
													  			 &intValue, 0);
							/* compare checksums */
							if ((retval == EBL_BF_SECURE_FILE_OK) &&
								(checksum == intValue))
							{
								retval = EBL_BF_SECURE_FILE_CHECKSUM_OK;
							}
							else
							{
								retval = EBL_BF_SECURE_FILE_CHECKSUM_CORRUPT;
							}
						}	
						break;
					}
					default:
					{
						/* read length of unknown value and calculate checksum
						*/
						intValue = 0;
						retval = EBLSecureFileManager_loadInt(filehandle,
															  &intValue,
															  &checksum);

						if (retval == EBL_BF_SECURE_FILE_OK && intValue >= 0 &&
							intValue < EBL_C_SECURE_FILE_MAX_ALLOC)
						{
							valueBufHandle = slim_handle_alloc(intValue+1);

							if (valueBufHandle)
							{
								valueBuf = slim_handle_lock(valueBufHandle);

								retval = EBLSecureFileManager_loadBuf(filehandle,
																	  intValue,
																	  valueBuf,
																	  &checksum);

								slim_handle_unlock(valueBufHandle);
								slim_handle_free(valueBufHandle);
							}
							else
							{
								retval = EBL_BF_SECURE_FILE_ERROR;
							}
						}
						else
						{			 
							retval = EBL_BF_SECURE_FILE_CHECKSUM_CORRUPT;
						}
						break;
					}
				}

			}
		}
		
		if (retval == EBL_BF_SECURE_FILE_CHECKSUM_OK)
		{	
			ret = timestamp;
		}
	}

	if (filehandle != -1)
	{
		slimFileClosePeer(filehandle);
	}
		
	return ret;
}

slim_bool EBLSecureFileManager_chooseValidFile(hEBL self,
		  slim_int in_timestampFileOne, slim_int in_timestampFileTwo,
		  slim_int* out_currentFilestamp)
{
	slim_bool fileIsOne;

	/* both files are valid */
	if ((in_timestampFileOne > 0) && (in_timestampFileTwo > 0))
	{			
		if (in_timestampFileOne >= in_timestampFileTwo)
		{
			/* check overflow... constant 100 is no special number */
			if ((in_timestampFileOne - in_timestampFileTwo) > 100)
			{
				fileIsOne = slim_false;
				*out_currentFilestamp = in_timestampFileTwo;
			}
			else	
			{
				fileIsOne = slim_true;
				*out_currentFilestamp = in_timestampFileOne;
			}
		}
		else
		{
			/* check overflow... constant 100 is no special number */
			if ((in_timestampFileTwo - in_timestampFileOne) > 100)
			{
				fileIsOne = slim_true;
				*out_currentFilestamp = in_timestampFileOne;
			}
			else
			{
				fileIsOne = slim_false;
				*out_currentFilestamp = in_timestampFileTwo;
			}
		}		
	}
	else
	{
		if (in_timestampFileTwo > 0)
		{
			fileIsOne = slim_false;
			*out_currentFilestamp = in_timestampFileTwo;
		}
		else
		{
			fileIsOne = slim_true;
			*out_currentFilestamp = in_timestampFileOne;
		}
	}

	return fileIsOne;
}

void EBLSecureFileManager_deleteAndCopyBackup(slim_char* in_filename,
	 slim_char* in_postfix)
{

	slim_handle 	tmpFilenameFromHandle;
	slim_char* 		tmpFilenameFrom;
	slim_handle		tmpFilenameToHandle;
	slim_char*		tmpFilenameTo;
	slim_int		filehandleFrom = -1;
	slim_int		filehandleTo = -1;
	slim_int		iPartWritten;
	slim_int		iPartRead;
	slim_char		buf;
	slim_bool		delret;

	tmpFilenameFromHandle = slim_handle_alloc(slim_strlen(in_filename) +
							slim_strlen(EBL_C_SECURE_FILE_POSTFIX_ONE) + 1);

	if(tmpFilenameFromHandle)
	{

		tmpFilenameFrom = slim_handle_lock(tmpFilenameFromHandle);
		slim_strcpy(tmpFilenameFrom, in_filename);

		tmpFilenameToHandle = slim_handle_alloc(slim_strlen(in_filename) +
							  slim_strlen(EBL_C_SECURE_FILE_POSTFIX_TWO) + 1);

		if (tmpFilenameToHandle)
		{
			tmpFilenameTo = slim_handle_lock(tmpFilenameToHandle);
			slim_strcpy(tmpFilenameTo, in_filename);


			if (slim_strcmp(in_postfix, EBL_C_SECURE_FILE_POSTFIX_ONE) == 0)
			{
				slim_strcat(tmpFilenameFrom, EBL_C_SECURE_FILE_POSTFIX_TWO);
				slim_strcat(tmpFilenameTo, EBL_C_SECURE_FILE_POSTFIX_ONE);
			}
			else
			{
				slim_strcat(tmpFilenameFrom, EBL_C_SECURE_FILE_POSTFIX_ONE);
				slim_strcat(tmpFilenameTo, EBL_C_SECURE_FILE_POSTFIX_TWO);
			}

			/* First delete corrupted file, if file exists, copy backup */
			delret = slimFileDeletePeer(tmpFilenameTo);

			/* now copy backup file to corrupted file */
			filehandleFrom = slimFileOpenPeer(tmpFilenameFrom, SLIM_STREAM_READ);
			filehandleTo = slimFileOpenPeer(tmpFilenameTo, SLIM_STREAM_WRITE);

			if ((filehandleFrom != -1) && (filehandleTo != -1))
			{ 
				while ((iPartRead = slimFileReadPeer(filehandleFrom, &buf, 1)) > 0)
				{
					iPartWritten = slimFileWritePeer(filehandleTo, &buf, iPartRead);
				}
			}

			slimFileClosePeer(filehandleFrom);
			slimFileClosePeer(filehandleTo);

			slim_handle_unlock(tmpFilenameToHandle);
			slim_handle_free(tmpFilenameToHandle);
		}
			
		slim_handle_unlock(tmpFilenameFromHandle);
		slim_handle_free(tmpFilenameFromHandle);
	}
}

slim_bool EBLSecureFileManager_validateManagedFiles(hEBL self,
		  slim_char *in_filename, slim_int in_filenameLength, 
		  slim_int* out_currentTimestamp)
{
	slim_bool fileIsOne = slim_true;
	slim_char* tmpFilename;
	slim_handle tmpFilenameHandle;
	slim_int timestampFileOne;
	slim_int timestampFileTwo;

	/* Validate first file */
	tmpFilenameHandle = slim_handle_alloc(in_filenameLength +
						slim_strlen(EBL_C_SECURE_FILE_POSTFIX_ONE) + 1);

	if (tmpFilenameHandle)
	{
		tmpFilename = slim_handle_lock(tmpFilenameHandle);

		slim_strcpy(tmpFilename, in_filename);
		slim_strcat(tmpFilename, EBL_C_SECURE_FILE_POSTFIX_ONE);
		timestampFileOne = EBLSecureFileManager_checkFile(self, tmpFilename);
		
		slim_handle_unlock(tmpFilenameHandle);
		slim_handle_free(tmpFilenameHandle);

		/* Validate second file */
		tmpFilenameHandle = slim_handle_alloc(in_filenameLength +
							slim_strlen(EBL_C_SECURE_FILE_POSTFIX_TWO) + 1);

		if (tmpFilenameHandle)
		{
			tmpFilename = slim_handle_lock(tmpFilenameHandle);

			slim_strcpy(tmpFilename, in_filename);
			slim_strcat(tmpFilename, EBL_C_SECURE_FILE_POSTFIX_TWO);
			timestampFileTwo = EBLSecureFileManager_checkFile(self, tmpFilename);

			/* Check if a file has to be copied */
			if ((timestampFileOne < 0) && (timestampFileTwo > 0))
			{
				/* file1 is corrupted, file2 is valid, delete file and copy backup */
				EBLSecureFileManager_deleteAndCopyBackup(in_filename,
														EBL_C_SECURE_FILE_POSTFIX_ONE);
			}
			if ((timestampFileTwo < 0) && (timestampFileOne > 0))
			{
				/* file2 is corrupted, file1 is valid, delete file and copy backup */
				EBLSecureFileManager_deleteAndCopyBackup(in_filename,
														EBL_C_SECURE_FILE_POSTFIX_TWO);
			}

			slim_handle_unlock(tmpFilenameHandle);
			slim_handle_free(tmpFilenameHandle);

			fileIsOne = EBLSecureFileManager_chooseValidFile(self, timestampFileOne,
															timestampFileTwo,
															out_currentTimestamp);
		}
	}
	return fileIsOne;
}

slim_bool EBLSecureFileManager_initialize(hEBL self)
{
    slim_bool ret = slim_false;
	sEBL* iself;
	hEBLSecureFileManager sfm;
    sEBLSecureFileManager *isfm;
		
	iself = slim_handle_lock(self);
    sfm = slim_handle_alloc(sizeof(sEBLSecureFileManager));
    if ( sfm != slim_nil )
	{
        isfm = slim_handle_lock(sfm);		
        EBLList_initialize(&isfm->fSecureFiles, sizeof(hEBLSecureFile));

        isfm->fCurrentMaxID = 1;
        slim_handle_unlock(sfm);
		ret = EBLSecureFileManager_Register_SecureFileManager(sfm, self);
    }

	slim_handle_unlock(self);
    return ret;
}

void EBLSecureFileManager_finalize(hEBLSecureFileManager self)
{
	sEBLSecureFileManager* iself;
	
	iself = slim_handle_lock(self);

	/* First free all registered bookmarks */
	while (EBLList_isEmpty(&iself->fSecureFiles)== slim_false)
	{
		slim_pix id = 0;

		id = EBLList_first(&iself->fSecureFiles);

#ifdef STB_PATCHES_131
		if (id)
#else
		if (id > 0)
#endif
		{
			EBLSecureFileManager_RemoveFileFromSecurefilemanager(self, (slim_int)id);
		}
	}
  
	/* Free EBLList which is used in the bookmarkmanager*/
	EBLList_finalize(&iself->fSecureFiles);
  
	/* Free bookmarkmanager for itself */
	slim_handle_unlock(self);
	slim_handle_free(self);
}

slim_int EBLSecureFileManager_AddFileToSecurefilemanager
		  (hEBLSecureFileManager self, slim_char *in_filename,
		   slim_int in_filenameLength)
{
	slim_int	ret = -1;
	slim_int	currentTimestamp = 0;

    if ( in_filename != slim_nil )
    {
        sEBLSecureFileManager* iself;
        hEBLSecureFile file;
        sEBLSecureFile* iFile;
        TString tStr = String_NewSS(in_filename, in_filenameLength);
    
        iself = slim_handle_lock(self);  

		file = slim_handle_alloc(sizeof(sEBLSecureFile));

		if (file)
		{
			iFile = slim_handle_lock(file);

			iFile->fFilename = tStr;
			iFile->fIsOne = EBLSecureFileManager_validateManagedFiles(self,
												in_filename, in_filenameLength,
												&currentTimestamp);		
			if (currentTimestamp < 0)
			{
				currentTimestamp = 1;
			}
			iFile->fTimestamp = currentTimestamp;
			
			iself->fCurrentMaxID++;
			slim_handle_unlock(file);

			iFile->fID = (slim_int)EBLList_append(&iself->fSecureFiles, &file);
			ret = iFile->fID;
		}
		else
		{
			if (tStr)
			{
				TString_Delete(tStr);
				tStr = slim_nil;
			}	
		}
        slim_handle_unlock(self);

#ifdef STB_PATCHES_140
	TString_Remove(tStr, in_filenameLength);
#endif

    }

    return ret;
}

slim_bool EBLSecureFileManager_RemoveFileFromSecurefilemanager
		  (hEBLSecureFileManager self, slim_int in_id)
{
	slim_bool		ret = slim_false;

	sEBLSecureFileManager*	iself;
	hEBLSecureFile			file;
	sEBLSecureFile*			ifile;

	iself = slim_handle_lock(self);

	if (EBLList_order(&iself->fSecureFiles, (slim_pix)in_id) > -1)
	{
		EBLList_getItem(&iself->fSecureFiles, (slim_pix)in_id, &file);
	
		if (file)
		{
			ifile = slim_handle_lock(file);
			if (ifile->fFilename)
			{
				TString_Delete(ifile->fFilename);
			}
			slim_handle_unlock(file);

			EBLList_remove(&iself->fSecureFiles, (slim_pix)in_id);
			slim_handle_free(file);
			ret = slim_true;
		}
	}

	slim_handle_unlock(self);
	return ret;
}

void EBLSecureFileManager_calculateChecksum(slim_byte* datastream,
	 slim_int databits, slim_int* inout_crc)
{
    int i;

    if (inout_crc != slim_nil)
	{
	    for (i = 0; i < databits; ++i)
		{
        	(*inout_crc) ^= datastream[i];
    	}  
	}
}

slim_int EBLSecureFileManager_loadBuf(slim_int in_handle, slim_int in_buflen,
		 slim_byte* out_buf, slim_int* inout_checksum)
{
	slim_int ret = EBL_BF_SECURE_FILE_OK;
	slim_int iRead = 0, iPartRead;

	while ( iRead < in_buflen && ret == EBL_BF_SECURE_FILE_OK)
	{
		/* iPartRead is the number of read bytes */
		iPartRead = slimFileReadPeer(in_handle, &out_buf[iRead],
									 in_buflen-iRead);

		/* calculate checksum */    
		EBLSecureFileManager_calculateChecksum(out_buf, in_buflen,
											   inout_checksum);

		/* if result is less equal 0, an error occured */
		if (iPartRead <= 0)
		{
			ret = EBL_BF_SECURE_FILE_ERROR;			
		}
		/* Repeat reading bytes until requested size is completed */
		iRead += iPartRead;
	}

	return ret;
}

slim_int EBLSecureFileManager_loadInt(slim_int in_handle, slim_int* out_value,
		 slim_int* inout_checksum)
{
    slim_bool ret = EBL_BF_SECURE_FILE_OK;
    slim_int *pbuf;
    slim_byte buf[sizeof(slim_int)];

	*out_value = 0;
    pbuf = (slim_int *)buf;

    /* load exactly four bytes */
    ret = EBLSecureFileManager_loadBuf(in_handle, sizeof(slim_int), buf,
									   inout_checksum);
    *out_value = *pbuf;
    return ret;
}

slim_int EBLSecureFileManager_saveBuf(slim_int in_handle, slim_int in_buflen,
		 slim_byte* in_buf, slim_int *inout_iWritten, slim_int iWriteLimit,
		 slim_int* inout_checksum )
{
	slim_int iToWrite = 0, iPartWritten;
	slim_int ret = EBL_BF_SECURE_FILE_OK;

	/* check the max limit of bytes to save. -1 means unlimited */
	if (iWriteLimit > 0)
	{
		if ((*inout_iWritten) + in_buflen > iWriteLimit)
		{
			return EBL_BF_SECURE_FILE_LIMIT_REACHED;
		}
    }

	/* calculate checksum */    
	EBLSecureFileManager_calculateChecksum(in_buf, in_buflen, inout_checksum);

	/* write bytes until all bytes have been written or the harddisk is full */
	while ( iToWrite < in_buflen )
	{
		iPartWritten = slimFileWritePeer(in_handle, &in_buf[iToWrite],
										 in_buflen-iToWrite);

		/* An error occured... may be disc is full */
		if ( iPartWritten < 0 )
		{
			return EBL_BF_SECURE_FILE_DISKFULL;
			break;
		}
	iToWrite += iPartWritten;  
	}

	/* return the number of written bytes */
	(*inout_iWritten)+=iToWrite;

	return ret;    
}

slim_bool EBLSecureFileManager_saveInt(slim_int in_handle, slim_int in_val,
		  slim_int* inout_iWritten, slim_int iWriteLimit,
		  slim_int* inout_checksum)
{

    slim_byte buf[sizeof(slim_int)];
    slim_int* pbuf;

    pbuf = (slim_int *)buf;
	*pbuf = in_val;

    /* write exactly four bytes */
    return EBLSecureFileManager_saveBuf(in_handle, sizeof(slim_int), buf,
										inout_iWritten, iWriteLimit,
										inout_checksum);
}

void EBLSecureFileManager_turnFile(hEBLSecureFileManager self, slim_int in_id)
{
	sEBLSecureFileManager* iself;
	slim_int max = 0;
	hEBLSecureFile file;
	sEBLSecureFile* ifile;
	slim_pix pix;
	slim_int i;

	iself = slim_handle_lock(self);

	max = EBLList_length(&iself->fSecureFiles);
	for (i = 0; i < max; i++)
	{
		pix = EBLList_nth(&iself->fSecureFiles, i);
		EBLList_getItem(&iself->fSecureFiles, pix, &file);

		if (pix != 0)
		{
			ifile = slim_handle_lock(file);
			if (ifile->fID == in_id )
			{
				/* Turn files */
				ifile->fIsOne = !(ifile->fIsOne);				
			}
			slim_handle_unlock(file);
		}
	}
}

slim_int EBLSecureFileManager_increaseTimestamp(hEBLSecureFileManager self,
												slim_int in_id)
{
	sEBLSecureFileManager*	iself;
	slim_int				max = 0;
	slim_int 				i;
	slim_pix				pix;
	hEBLSecureFile			file;
	sEBLSecureFile*			ifile;
	slim_int				tmpTimestamp = -1;

	iself = slim_handle_lock(self);

	max = EBLList_length(&iself->fSecureFiles);

	if (max > 0)
	{
		for (i = 0; i < max; i++)
		{
			pix = EBLList_nth(&iself->fSecureFiles, i);
			EBLList_getItem(&iself->fSecureFiles, pix, &file);
	
			if (pix != 0)
			{
				ifile = slim_handle_lock(file);
				if (ifile->fID == in_id)
				{
					ifile->fTimestamp++;
					tmpTimestamp = ifile->fTimestamp;
					break;
				}
				slim_handle_unlock(file);
			}
		}
	}

	slim_handle_unlock(self);

	return tmpTimestamp;
}

slim_handle EBLSecureFileManager_getFilenameTimestampByID
			(hEBLSecureFileManager self, slim_int in_id, slim_int* out_timestamp)
{
	slim_char* tmpFilename = slim_nil;
	slim_char* filename = slim_nil;
	sEBLSecureFileManager* iself;
	slim_handle tmpFilenameHandle = slim_nil;
	hEBLSecureFile file;
	sEBLSecureFile* ifile;
	slim_int max = 0, i;
	slim_pix pix;
	slim_bool canBreak = slim_false;

	iself = slim_handle_lock(self);
	
	max = EBLList_length(&iself->fSecureFiles);
	if (max > 0)
	{
		for ( i = 0; i < max; i++ )
		{
			pix = EBLList_nth(&iself->fSecureFiles, i);
			EBLList_getItem(&iself->fSecureFiles, pix, &file);
	
			if (pix != 0)
			{
				ifile = slim_handle_lock(file);
				if (ifile->fID == in_id)
				{
					canBreak = slim_true;
					if (out_timestamp != slim_nil)
					{
						*out_timestamp = ifile->fTimestamp;
					}			
	
					if (ifile->fFilename)
					{
						if (TString_Length(ifile->fFilename) > 0)
						{
							slim_int allocated_size = TString_Length(ifile->fFilename) +
							  slim_strlen(EBL_C_SECURE_FILE_POSTFIX_ONE) + 1;

							tmpFilenameHandle = slim_handle_alloc(allocated_size);

							if (tmpFilenameHandle)
							{
								filename = TString_Lock(ifile->fFilename);

								tmpFilename = slim_handle_lock(tmpFilenameHandle);
								slim_memset(tmpFilename, 0, allocated_size);
								slim_strcpy(tmpFilename, filename);
														
								/* Check which file is the current file to use */
								if (ifile->fIsOne)
								{
									slim_strcat(tmpFilename, EBL_C_SECURE_FILE_POSTFIX_ONE);
								}
								else
								{
									slim_strcat(tmpFilename, EBL_C_SECURE_FILE_POSTFIX_TWO);
								}
											
								slim_handle_unlock(tmpFilenameHandle);
								TString_Unlock(ifile->fFilename);
							}
						}
					}
				}
	
				slim_handle_unlock(file);
			}
	
			if (canBreak == slim_true)
			{
				break;
			}
		}
	}

	slim_handle_unlock(self);
	return tmpFilenameHandle;
}

slim_int EBLSecureFileManager_openFile(hEBLSecureFileManager self,
		 slim_int in_id, slim_int in_mode, slim_int* out_timestamp)
{
	slim_handle filenameHandle = slim_nil;
	slim_char*	filename = slim_nil;
	slim_int	retval = -1;
	
	filenameHandle = EBLSecureFileManager_getFilenameTimestampByID
					 (self, in_id, out_timestamp);

	if (filenameHandle != slim_nil)
	{
		filename = slim_handle_lock(filenameHandle);

		if (in_mode & (SLIM_STREAM_WRITE | SLIM_STREAM_CREATE))
		{
			EBLSecureFileManager_deleteFile(self, filename, -1);
			EBLSecureFileManager_turnFile(self, in_id);

			if (out_timestamp != slim_nil)
			{
				if (*out_timestamp > 0)
				{
					*out_timestamp = EBLSecureFileManager_increaseTimestamp
									 (self, in_id);
				}
			}
		}
		retval = slimFileOpenPeer(filename, in_mode);	
		slim_handle_unlock(filenameHandle);
		slim_handle_free(filenameHandle);
	}

	return retval;
}

slim_bool EBLSecureFileManager_closeFile(hEBLSecureFileManager self,
		  slim_int in_handle)
{
    slimFileClosePeer(in_handle);
	return slim_true;
}

void EBLSecureFileManager_deleteFile(hEBLSecureFileManager self,
	 slim_char *in_name, slim_int in_id)
{
	slim_handle	nameHandle = slim_nil;

	if (in_name == slim_nil)
	{
		/* Look for filename by given ID */
		if (in_id > 0)
		{
			nameHandle = EBLSecureFileManager_getFilenameTimestampByID
						 (self, in_id, slim_nil);
			in_name = slim_handle_lock(nameHandle);
		}
	}

	if (in_name != slim_nil)
	{
   		slimFileDeletePeer(in_name);
	}
	if (nameHandle != slim_nil)
	{
		slim_handle_unlock(nameHandle);
		slim_handle_free(nameHandle);
	}
}
#endif
