/*****************************************************************************
*  Copyright (c) 1995 - 2005  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in NDS Limited
*  and may not be used except in accordance with the terms of the licence that you
*  have entered into with NDS Limited.
*  Use of this material without an express licence from NDS Limited shall be an
*  infringement of copyright and any other intellectual property rights that may
*  be incorporated with this material.
******************************************************************************
*
*  Project Name        :    NDS Core
*  Task/Module Name    :    Flash Filing System
*  File Name           :    ffsramls.h
*  Author              :    karuppaiya.k
*  Creation Date       :    18-March-2010
*
*  Description         :    Prototypes of function newly defined for FFS-Read cache.
*                      :    Mainly function to build Active file list in RAM.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*    $Revision:   1.0  $$Author:     $$Date:
*
******************************************************************************/

#ifdef FFS_USED

#ifndef FFSRAMLS_H_INCLUDED
#define FFSRAMLS_H_INCLUDED

#ifdef __cplusplus
extern "C" {
#endif

#include "ffs_int.h"

#ifdef FFS_READ_CACHE_ENABLE

/******************************************
 *
 * Constants and Types
 *
 ******************************************/

#define FFS_INVALID_FILE_JOURNAL_OFFSET         (0xFFFFFFFE)
#define FFS_INVALID_FIRST_DATA_JOURNAL_OFFSET   (0xFFFFFFFE)

/* The File Journal marks the creation of a file and defines its length for RAM-Active file List */
typedef struct ffs_active_files_list_file_journal
{
    UBYTE   journal_type;

#ifdef FFS_CRC_ENABLED
	UBYTE reserved_1[3];	/* Added for padding */
	ULONG	checksum;
#else
    UBYTE   checksum;
#endif /* FFS_CRC_ENABLED */

    USHORT  file_id;
#ifdef FFS_CRC_ENABLED
	UBYTE reserved_2[2];	/* Added for padding */
#endif /* FFS_CRC_ENABLED */
    ULONG   file_length;  /* Byte length of the file */
    USHORT  filename_length;
    UBYTE   filename[FFS_MAX_FILENAME_LENGTH];  /* Filename payload may extend several bytes */

} FFS_ACTIVE_FILES_LIST_FILE_JOURNAL;

typedef struct ffs_active_files_offsets
{
    ULONG   file_journal_offset;
    ULONG   first_data_journal_offset;

} FFS_ACTIVE_FILES_OFFSETS;

typedef struct ffs_active_files_ram_list
{
    MEMORY_TAG                          next_tag;
    MEMORY_TAG                          prev_tag;
    FFS_ACTIVE_FILES_OFFSETS            offset;
    FFS_ACTIVE_FILES_LIST_FILE_JOURNAL  file_journal;
    /* Donot appened any member here. add it at the top */
} FFS_ACTIVE_FILES_RAM_LIST;

/******************************************
 *
 * Global Variables
 *
 ******************************************/

/******************************************
 *
 * API
 *
 ******************************************/



/****************************************************************************
 *
 *  Function Name : ffs_FindFileFromActiveList
 *  Description   : to find a particular file in the ActiveFile List in RAM either by using file_id or fileanme or both.
 *
 *
 *  Arguments In  : file_id_in      file id of the file to be identified.
 *                      filename_in      file name of the file to be identified.
 *
 *  Modifies      : file_Info_out       receives file journal info & file journal and first data jorunal offset in flash, if the file identified.
 *                      tag_found_out       receives the memory tag value of the element if the file identified.
 *
 *  Returns       : FFS_ERR_OK          Success
 *                  FFS_ERR_FILE_NOT_FOUND     if the reequested file does not exist in the list.
 *                  FFS_ERR_PARAMETER if the input arugument is invalid.
 *
 ******************************************************************************/
extern FFS_ERROR ffs_FindFileFromActiveList(const USHORT file_id_in, const UBYTE* filename_in
              , FFS_ACTIVE_FILES_RAM_LIST* file_Info_out, MEMORY_TAG* tag_found_out);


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
extern FFS_ERROR ffs_DeleteFileFromActiveList(const UBYTE* filename_in, ULONG *file_offset_out);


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
extern STATUS ffs_ActiveFileListLink (FFS_ACTIVE_FILES_RAM_LIST* new_file_in, MEMORY_TAG new_tag_in);


/****************************************************************************
 *
 *  Function Name : ffs_AppendFileInActiveList
 *  Description   :  Adding the new element (file journal) to the existing Active file List in RAM.
 *
 *
 *  Arguments In  : header_in    ptr to the file journal to be added in the list as new.
 *                      file_offset_in   offset of the file jorunal where it is actually starts at the flash.
 *
 *  Modifies      :
 *
 *  Returns       : OK          Success
 *                  NOT_OK     if failed while lock or unlock CMI memory.
 *
 ******************************************************************************/
extern STATUS ffs_AppendFileInActiveList(const FFS_FILE_JOURNAL* file_jour_in, const UBYTE *filename_in, const ULONG file_offset_in);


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
extern STATUS ffs_FlushActiveList(void);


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
extern FFS_ERROR ffs_SetDataOffsetInActiveList(const USHORT file_id_in, ULONG data_offset_in);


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
extern FFS_ERROR ffs_ActiveFileListPrint(void);

/****************************************************************************
 *
 *  Function Name : ffs_IsThisFileHasDataJournal
 *  Description   : Check this file has data journal using FFS read cache
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK          Success
 *                  FFS_ERR_FILE     failed while lock or unlock CMI memory.
 *
 ******************************************************************************/

extern FFS_ERROR ffs_IsThisFileHasDataJournal(const USHORT file_id);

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


extern FFS_ERROR ffs_GetNoOfActiveFilesfromReadCache(UBYTE *dir_name, ULONG *no_of_active_files);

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

extern FFS_ERROR ffs_GetAllActiveFileInfofromReadCache(UBYTE *dir_name, FFS_ACTIVE_FILES_INFO *ffs_active_file_info);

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

extern FFS_ERROR ffs_DeleteAllFilesInDir_fromReadCache(const UBYTE *dirname);


#else

#error "As because some of use cases are not handled,It is not recommeded to use FFS without enabling FFS_READ_CACHE_ENABLE"
/* For example : CQs like 1143742 and 1291189 */

#endif /*FFS_READ_CACHE_ENABLE*/


#ifdef __cplusplus
};
#endif

#endif /* FFSRAMLS_H_INCLUDED */

#endif /*FFS_USED*/

