/*
	eblsecurefilemanager.h
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/*!
*	\file eblsecurefilemanager.h
*	\brief EBLSecurefileManager.h
*/

#ifndef EBL_SECURE_FILE_H
#define EBL_SECURE_FILE_H

#define EBL_BF_SECURE_FILE_OK            		0x1001
#define EBL_BF_SECURE_FILE_ERROR         		0x1002
#define EBL_BF_SECURE_FILE_DISKFULL      		0x1003
#define EBL_BF_SECURE_FILE_LIMIT_REACHED 		0x1004
#define EBL_BF_SECURE_FILE_CHECKSUM_OK			0x1005
#define EBL_BF_SECURE_FILE_CHECKSUM_CORRUPT		0x1006
#define EBL_BF_SECURE_FILE_TIMESTAMP_TAG		0x1007
#define EBL_BF_SECURE_FILE_READ_FINISHED		0x1008
#define EBL_BF_SECURE_FILE_CHECKSUM_TAG			0xffffffff

#define EBL_C_SECUREFILE_MAX_TIMESTAMP			10000
#define EBL_C_SECURE_FILE_POSTFIX_ONE			SLIM_T("1.dat")
#define EBL_C_SECURE_FILE_POSTFIX_TWO			SLIM_T("2.dat")
#define EBL_C_SECURE_FILE_MAX_ALLOC				1024

#include <slim/slim.h>
#include "ebl.h"
#include "eblprivate.h"

#ifdef EBL_USE_SECUREFILE_MANAGER

struct sEBLSecureFileManager_
{
    EBLList   fSecureFiles;
    slim_int  fCurrentMaxID;
};

typedef struct sEBLSecureFileManager_ sEBLSecureFileManager;

struct sEBLSecureFile_
{
    slim_bool	fIsOne;
    TString		fFilename;
    slim_int	fID;
	slim_int	fTimestamp;
};

typedef struct sEBLSecureFile_ sEBLSecureFile;

/*! \brief  Cyclic redundancy check.
 *
 *  This function produces the checksum of a datastream.
 *  This kind of handling is necessary because the EBLSecureFile structure
 *	represents a secure file system.
 *  To check if there are valid files available, this algorithm is used.
 */
void EBLSecureFileManager_calculateChecksum(slim_byte* datastream,
	 slim_int databits, slim_int* inout_crc);

slim_bool EBLSecureFileManager_initialize(hEBL self);

slim_bool EBLSecureFileManager_Register_SecureFileManager
		 (hEBLSecureFileManager in_securefilemanager, hEBL self);

void EBLSecureFileManager_finalize(hEBLSecureFileManager self);

slim_bool EBLSecureFileManager_validateManagedFiles(hEBL self,
		  slim_char *in_filename, slim_int in_filenameLength,
		  slim_int* out_currentTimestamp);

slim_int EBLSecureFileManager_loadBuf(slim_int in_handle, slim_int in_buflen,
		 slim_byte* out_buf, slim_int* inout_checksum);

slim_int EBLSecureFileManager_loadInt(slim_int in_handle, slim_int* out_value,
		 slim_int* inout_checksum);

slim_int EBLSecureFileManager_saveBuf(slim_int in_handle, slim_int in_buflen,
		 slim_byte* in_buf, slim_int *inout_iWritten, slim_int iWriteLimit,
		 slim_int* inout_checksum );

slim_bool EBLSecureFileManager_saveInt(slim_int in_handle, slim_int in_val,
		  slim_int* inout_iWritten, slim_int iWriteLimit,
		  slim_int* inout_checksum );

slim_int EBLSecureFileManager_checkFile(hEBL self, slim_char *in_filename);

slim_bool EBLSecureFileManager_chooseValidFile(hEBL self,
		  slim_int timestampFileOne, slim_int timestampFileTwo,
		  slim_int* out_currentTimestamp);

slim_int EBLSecureFileManager_increaseTimestamp(hEBLSecureFileManager self,
												slim_int in_id);

slim_handle EBLSecureFileManager_getFilenameTimestampByID
			(hEBLSecureFileManager self, slim_int in_id,
			slim_int* out_timestamp);

void EBLSecureFileManager_turnFile(hEBLSecureFileManager self, slim_int in_id);

void EBLSecureFileManager_deleteAndCopyBackup(slim_char* in_filename,
	 slim_char* in_postfix);

slim_int EBLSecureFileManager_AddFileToSecurefilemanager
		 (hEBLSecureFileManager self, slim_char *in_filename,
		 slim_int in_filenameLength);

slim_bool EBLSecureFileManager_RemoveFileFromSecurefilemanager
		  (hEBLSecureFileManager self, slim_int in_id);

/*! \brief  Open a file by the secure system.
 *
 *  This function opens a file. Additional there will be a checksum test
 *	enforced to prove if the file is valid.
 */
slim_int EBLSecureFileManager_openFile(hEBLSecureFileManager self,
		 slim_int in_id, slim_int in_mode, slim_int* out_timestamp);

/*! \brief  Close a file.
 *
 *  This function closes a file.
 */
slim_bool EBLSecureFileManager_closeFile(hEBLSecureFileManager self,
		  slim_int in_handle);

/*! \brief  Delete a file.
 *
 *  This function deletes a file.
 */

void EBLSecureFileManager_deleteFile(hEBLSecureFileManager self,
	 slim_char *in_name, slim_int in_id);


/*! \brief  Added for warning-less compilation. Description required
 *
 */
slim_bool EBL_Register_SecureFileManager
		  (hEBL self, hEBLSecureFileManager in_securefilemanager);
#endif
#endif
