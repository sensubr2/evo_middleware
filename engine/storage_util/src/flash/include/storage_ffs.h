/******************************************************************************
* Copyright (c) 2006 : NDS - News Digital Systems *
* *
* P R O P R I E T A R Y C O N F I D E N T I A L *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd. *
* without whose prior written permission its contents must not be published, *
* adapted or reproduced in any form or disclosed or issued to any third party.*
******************************************************************************/
/*! \file storage_ffs.h
* \brief API header file for flash related functionality.
*
* \module name STORAGE_UTIL
* \author RavichandranR
*
******************************************************************************/

#ifndef __FFS_INF_H__
#define __FFS_INF_H__

#ifdef FEATURE_FFS

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

/*************************************************************************
* Function Name: FFSINFDelete
**************************************************************************/
/*!
* @brief Delete a FFS file identified by file_id
*
* @return : FFS_ERR_OK if succesful else one of FFS_ERROR values
*
* @param[_in_] USHORT IN file_name of the file to be deleted
************************************************************************/
FFS_ERROR FFSINFDelete(_in_ UBYTE* file_name);

/*************************************************************************
* Function Name: FFSINFGetSize
**************************************************************************/
/*!
* @brief Get the size of an FFS file identified by file_id
*
* @return FFS_ERR_OK if succesful else one of FFS_ERROR values
*
* @param [_in_] USHORT file_id File id of the file
* [_out_] ULONG *file_size Size of the file
*
*
*************************************************************************/
FFS_ERROR FFSINFGetSize(_in_ ULONG file_id, _out_ ULONG* file_size);

/************************************************************************
* Function: FFSINFGetFileInfo
*************************************************************************/
/*!
*@brief Get the file Id and size of an opened FFS file
*
*@return: FFS_ERR_OK if succesful else one of FFS_ERROR values
*
* @param:
* [_in_] file_name of the file
* [_out_] *file_id File id of the file
* [_out_] *file_size Size of the file
*************************************************************************/
FFS_ERROR FFSINFGetFileInfo(_in_ UBYTE *file_name, _out_ ULONG *file_id, 
    _out_ ULONG *file_size);

/************************************************************************
* Function: FFSINFRead
*************************************************************************/
/*!
*  @brief Read a FFS file identified by file_id, from
* "offset" bytes upto "size" bytes into "data"
*
* @return: FFS_ERR_OK if succesful else one of FFS_ERROR values
*
* @param:
* [_in_] file_id File id of the file
* [_in_] offset Offset into file from where "read" should
* begin
* [_in_] size Length of the data to be read from file
* [_out_] data UBYTE array into which data is read
*************************************************************************/
FFS_ERROR FFSINFRead(_in_ ULONG file_id, _in_ ULONG offset, _out_ UBYTE *data,
    _in_ ULONG* size);

/************************************************************************
* Function: FFSINFWrite
*************************************************************************/
/*!
* @brief Write block of "data" to an FFS file identified
* by file_id, starting from "offset" bytes upto "size"
*
* @return: FFS_ERR_OK if succesful else one of FFS_ERROR values
*
*
* @param:
* [_in_] file_id File id of the file
* [_in_] offset Offset into file from where "write" should
* begin
* [_in_] size Length of the data to be written to file
* [_in_] data UBYTE array from which data is written
*************************************************************************/
FFS_ERROR FFSINFWrite(_in_ ULONG file_id, _in_ ULONG offset, _in_ UBYTE *data,
    _in_ ULONG size);


/************************************************************************
* Function: FFSINFGetFile
*************************************************************************/
/*!
* @brief Opens an existing file or creates a new file.
* Argument file_size is used only when the file_mode is
* O_WRONLY OR O_RDWR, to determine the size of the
* file to be created.
* 1) If the file_mode is O_RDONLY, file is just opened.
* 2) If the file_mode is O_WRONLY or O_RDWR, then try to
* create the file. If the file already exists, then
* delete it and recreate it
*
* @return: FFS_ERR_OK if succesful else one of FFS_ERROR values
*
*
* @param:
* [_in_]IN file_name First time the file is identified by name
* [_in_] file_mode READ, WRITE or READ_WRITE
* [_in_] file_size Size of the file.
* [_out_] file_id ID of the file opened/Got
***************************************************************************/

FFS_ERROR FFSINFGetFile(_in_ UBYTE *file_name, _in_ OPEN_MODE file_open_mode, 
    _in_ ULONG file_size,_in_ BOOLEAN create, _out_ ULONG* file_id);

/************************************************************************
* Function: FFSINFGetFileData
*************************************************************************/
/*!
* @brief Get the contents of a file identified by file_name.
* This function allocates memory for file data and
* returns the pointer to it.
*
* @return: The pointer to file data is sucessful, else NULL
*
*
* @param:
* [_in_] file_name Name of the file to be read `
* [_out_] size Size of the file.
*
*************************************************************************/
UBYTE* FFSINFGetFileData(_in_ UBYTE *file_name, _out_ ULONG* size);

/************************************************************************
* Function: FFSINFClose
*************************************************************************/
/* !
* @brief Close the requested opened file identified by file ID.
*
* @return: FFS_ERR_OK if succesful else one of FFS_ERROR values
*
*
* @param:
* [_in_] file ID.
*
************************************************************************/
FFS_ERROR FFSINFClose(_in_ ULONG file_id);

/************************************************************************
* Function: FFSINFCreateDirectory
*************************************************************************/
/* !
* @brief Creates new directory in FF
* @param:   IN directory name
* @return: FFS_ERR_OK if succesful else one of FFS_ERROR values
*
*
************************************************************************/
FFS_ERROR    FFSINFCreateDirectory(_in_ UBYTE *directory_name);

/************************************************************************
* Function: FFSINFDeleteDirectory
*************************************************************************/
/* !
* @brief Delete existing directory in FFS
* @param:   IN directory name
* @return: FFS_ERR_OK if succesful else one of FFS_ERROR values
*
*
************************************************************************/
FFS_ERROR    FFSINFDeleteDirectory(_in_ UBYTE *directory_name);

/************************************************************************
* Function: FFSINFGetNumOfFiles
*************************************************************************/
/* !
* @brief Returns number of files of given directory and within the directories
* @param:   IN directory name
* @return: Number of available files
*
*
************************************************************************/
ULONG FFSINFGetNumOfFiles(_in_ UBYTE *directory_name);

/************************************************************************
* Function: FFSINFGetFileNames
*************************************************************************/
/* !
* @brief List of file names of given directory and within the directories
* @param: IN - directory name 
*         IN_OUT - number of Files as input, file names are output
* @return: FFS_ERR_OK if succesful else one of FFS_ERROR values
*
*
***********************************************************************/
FFS_ERROR FFSINFGetFileNames(_in_ UBYTE *directory_name,
                                    _in_out_ FFS_ACTIVE_FILES_INFO *active_file_info);
#endif /* FEATURE_FFS */

#endif /* __FFS_INF_H__*/

