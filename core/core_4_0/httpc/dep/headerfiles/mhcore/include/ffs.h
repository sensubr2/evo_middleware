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
*  Project Name        :    A3
*  Task/Module Name    :    Flash Filing System
*  File Name           :    ffs.h
*  Author              :    Luc Kennedy-Lamb
*  Creation Date       :    Thu 11 August 2005
*
*  Description         :    Flashing Filing System Public API
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.0  $$Author:   prakashk  $$Date:   Nov 02 2006 12:39:12  $
*
******************************************************************************/

#ifdef FFS_USED
#ifndef FFS_H_INCLUDED
#define FFS_H_INCLUDED

#ifdef __cplusplus
extern "C" {
#endif


/******************************************
 *
 * API
 *
 ******************************************/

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
extern FFS_ERROR FFS_Init(void);


/****************************************************************************
 *
 *  Function Name : FFS_Task
 *  Description   : The FFS task implementation.
 *                  It listens to call events on its queue and then calls
 *                  the FFS internal API to execute them.
 *
 *  Arguments In  : pdata       Not used.
 *
 *  Modifies      :
 *
 *  Returns       : Never
 *
 ******************************************************************************/
extern void FFS_Task(void *pdata);


/****************************************************************************
 *
 *  Function Name : FFS_Format
 *  Description   : Formats the FFS volume which destroys all file content.
 *                  Should only be called from the STB factory reset screen.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *
 ******************************************************************************/
extern FFS_ERROR FFS_Format(void);


/****************************************************************************
 *
 *  Function Name : FFS_Open
 *  Description   : Opens an existing file or creates a new file.
 *
 *  Arguments In  : filename    Filename of the file to open.
 *                  file_size   Byte length of the file.  For new files
 *                              this is used to specify the file length.
 *                              for existing files this field is ignored.
 *                  create      If TRUE, the file is created.  If a file
 *                              exists with the same name it is first deleted.
 *                              If FALSE, the file must already exist
 *                              otherwise the error FFS_ERR_FILE_NOT_FOUND is
 *                              generated.
 *
 *  Modifies      : file_id     Receives the file identifier for the file.
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FILE_NOT_FOUND - Files does not exist.
 *                  FFS_ERR_OUT_OF_SPACE - There is no room in the FFS volume.
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *
 ******************************************************************************/
extern FFS_ERROR FFS_Open(const UBYTE *filename,OPEN_MODE open_mode, const ULONG file_size,
                          const BOOLEAN create,  USHORT *file_id, const ULONG open_flag);



/****************************************************************************
 *
 *  Function Name : FFS_Close
 *  Description   : Close the requested opened file
 *
 *  Arguments In  : filename    Filename of the file to open.
 *            file_id     file identifier for the file.
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FILE_NOT_FOUND - Files does not exist.
 *
 ******************************************************************************/


extern FFS_ERROR FFS_Close(const ULONG file_id);


/****************************************************************************
 *
 *  Function Name : FFS_Write
 *  Description   : Writes a block of data to a file.
 *
 *  Arguments In  : file_id     The file identifier.
 *                  offset      The byte offset into the file where the data
 *                              should be written to.
 *                  data        Pointer to the data.
 *                  length      The byte length of the data block.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_OUT_OF_SPACE - Volume full.
 *                  FFS_ERR_END_OF_FILE - Attempted to write beyond end of file.
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *
 ******************************************************************************/
extern FFS_ERROR FFS_Write(const USHORT file_id, const ULONG offset,
                           const UBYTE *data, const ULONG length, const ULONG write_flag);


/****************************************************************************
 *
 *  Function Name : FFS_Read
 *  Description   : Reads a block of data from a file.
 *
 *  Arguments In  : file_id     The file identifier.
 *                  offset      The byte offset into the file where the data
 *                              should be read from.
 *                  data        Pointer to the data.
 *                  length      The byte length of the data block.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FILE_ERROR - Corrupt file.
 *                  FFS_ERR_END_OF_FILE - Attempt to read beyond end of file.
 *
 ******************************************************************************/
extern FFS_ERROR FFS_Read(const USHORT file_id, const ULONG offset,
                          UBYTE *data,  ULONG * length);


/****************************************************************************
 *
 *  Function Name : FFS_Delete
 *  Description   : Deletes a file.
 *
 *  Arguments In  : filename    Name of the file.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FILE_NOT_FOUND - Files does not exist.
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *
 ******************************************************************************/
extern FFS_ERROR FFS_Delete(const UBYTE *filename);


/****************************************************************************
 *
 *  Function Name : FFS_GetFileInfo
 *  Description   : Gets information on a specific file.
 *
 *  Arguments In  : filename        Name of the file.
 *
 *  Modifies      : file_id         Receives the file_id
 *                  file_size       Receives the file size
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_PARAMETER      - Invalid parameter specified.
 *                  FFS_ERR_FILE_NOT_FOUND - File does not exist.
 *
 ******************************************************************************/
extern FFS_ERROR FFS_GetFileInfo(const UBYTE *filename, USHORT *file_id,
                                 ULONG *file_size);

/****************************************************************************
 *
 *  Function Name : FFS_GetFileSize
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
extern FFS_ERROR FFS_GetFileSize(const USHORT file_id, ULONG *file_size);

#ifdef __cplusplus
};
#endif

#endif /* FFS_H_INCLUDED */

#endif /*FFS_USED*/

