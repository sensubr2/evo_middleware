/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: Coding standards H file template

  ===========================================================================
  VSS file:    $Workfile:   fm.h  $    $Revision:   1.2  $
  VSS last change:    $Author:   rajeshj  $    $Date:   21 May 2007 15:22:26  $    $Modtime:   15 May 2007 15:30:56  $
  
\*****************************************************************************/

#ifndef _FM_H_
#define _FM_H_

/* File Manager */

/**********************************************************************
  FM_FILE defines the file handle structure. 
    The structure is returned by APIFMOpen() and is used in APIFMRead(),
    APIFMWrite() and APIFMSeek().
 **********************************************************************/

typedef struct
{
    MEMORY_TAG  ram_tag;  
    UBYTE       handle_no;
} FM_FILE;


/**********************************************************************
FM_SEEK_ORIGIN defines the origin of the offset in the APIFMSeek() function.

  FM_SEEK_SET	
    The file pointer is set at the offset from the start of the file. 
    The offset must be non-negative.
    file access pointer = offset
  FM_SEEK_CUR	
    The file pointer is set with respect to the current value of the file pointer.
    The offset can be negative or positive.
    file access pointer += offset
  FM_SEEK_END	
    The file pointer is set with respect to the end of the file. 
    file access pointer = end_of_file - modulus(offset)
 **********************************************************************/
typedef enum 
{
    FM_SEEK_SET,
    FM_SEEK_CUR,
    FM_SEEK_END
} FM_SEEK_ORIGIN;


/**********************************************************************
    Function declarations
 **********************************************************************/
#if (defined(BCM_MIPS32) && defined(__cplusplus)) ||((defined(ST20ICC) && defined(__cplusplus)) || (!defined(ST20ICC) && !defined(BCM_MIPS32) )) 
extern "C"{

/***************************************************************************
 Function Name  : APIFMOpen
 Description    : APIFMOpen() creates a new named file or opens an existing 
                  named file for writing and/or reading and returns a file handle.
                  
 Pre            : FM initialised (FMInit(void))
 Post           : 
 Parameters:    : 
    file_name	Pointer to a null terminated filename
    file_open_mode	The mode flag determining how the file is to be 
     opened or created and which device (FLASH, RAM, etc.) to use.
    file_size	The size of the file when the mode is to create a new file
    file_handle	Pointer to the caller's FM_FILE structure which is filled by the call
    p_p_obj_data	Pointer to pointer to start of file RAM cache

 Global Effects : Adds file entry in directroy list
 Returns:       :
    OK	Successful return
    ERR_FILE_PARAMETER	The file open mode flags are invalid.
    ERR_FILE_FILE_IN_USE	The file cannot be opened for writing as it is 
                      already open for writing by another client.
    ERR_FILE_NO_WRITE_TO_FLASH	Attempt to open a ROM file in write mode
    ERR_FILE_HANDLE_INVALID	Unable to create a new FFS Flash file
    ERR_FILE_NO_MEMORY	Unable to allocate memory


 ***************************************************************************/
STATUS APIFMOpen (const UBYTE *file_name, const UBYTE *file_open_mode, 
            ULONG *file_size, FM_FILE *file_handle, UBYTE **p_p_obj_data);



/***************************************************************************
 Function Name  : APIFMClose
 Description    : APIFMClose() closes an existing open file.
                  
 Pre            : FM initialised
 Post           : 
 Parameters:    : 
                  file_handle	Pointer to the caller's FM_FILE structure

 Global Effects : Removes file entry in directroy list
 Returns:       :
    OK	Successful return
    ERR_FILE_HANDLE_INVALID	The file_handle is invalid and is not associated 
                    with an open file.
    MEMORY_DISCARDED	Error locating the data associated with the file_handle

 ***************************************************************************/
STATUS APIFMClose (FM_FILE *file_handle);



/***************************************************************************
 Function Name  : APIFMRead
 Description    : APIFMRead() reads data from an existing file.
                  
 Pre            : FM initialised
 Post           : 
 Parameters:    : 
    buffer	    Pointer to buffer into which the data is read
    size	    Maximum size of data to be read
    file_handle	File descriptor
    length	    Pointer to ULONG to take number of bytes actually read

 
 Global Effects : Removes file handle entry from list
 Returns:       :
    OK	Successful return
    ERR_FILE_HANDLE_INVALID	The file_handle is invalid and is not associated 
              with an open file.
    MEMORY_DISCARDED	Error locating the data associated with the file_handle

 ***************************************************************************/
STATUS APIFMRead (void *buffer, ULONG size, FM_FILE *file_handle, ULONG *length);



/***************************************************************************
 Function Name  : APIFMWrite
 Description    : APIFMWrite() stores data in a file
                  
 Pre            : FM initialised
 Post           : 
 Parameters:    : 
    buffer	    Pointer to buffer containing data to write
    size	    Maximum size of data to be written
    file_handle	File handle associated with file
    length	    Pointer to ULONG to take number of bytes actually written
 
 Global Effects : 
 Returns:       :
    OK	Successful return
    ERR_FILE_HANDLE_INVALID	The file_handle is invalid and is not 
                            associated with an open file.
    ERR_FILE_INVALID_REQ	Invalid request: attempt writing file when opened in
                read only mode or attempt to read/write using invalid file handle
    ERR_FILE_EOF	Attempt to write past the end of the file. The function will 
                write bytes which are within the file but not beyond the end of the 
                file. The number of bytes written is returned in length.
    MEMORY_DISCARDED	Error locating the data associated with the file_handle
    ERR_FILE_NO_WRITE_TO_FLASH	Error writing to FFS FLASH.
 ***************************************************************************/
STATUS APIFMWrite (const void *buffer, ULONG size, FM_FILE *file_handle, ULONG *length);



/***************************************************************************
 Function Name  : APIFMRemove
 Description    : APIFMRemove() deletes (removes) a named file from the file system
                  
 Pre            : FM initialised
 Post           : 
 Parameters:    : 
    file_name	A valid file name 
    
 Global Effects : Removes file entry in directroy list
 Returns:       :
    OK	Successful return
    ERR_FILE_NOT_FOUND	The file has not been found in the file directory or 
        it's name is invalid (and so could not exist)
 ***************************************************************************/
STATUS APIFMRemove (const UBYTE *file_name);



/***************************************************************************
 Function Name  : APIFMSeek
 Description    : APIFMSeek() repositions the file access pointer.
                  
 Pre            : FM initialised
 Post           : 
 Parameters:    : 
    file_handle	File descriptor
    offset	The offset value in bytes
    origin	Defines the origin of the offset in the APIFMSeek function


    
 Global Effects : 
 Returns:       :
    OK	Successful return
    ERR_FILE_HANDLE_INVALID	The file_handle is invalid and is not associated 
            with an open file.
    ERR_FILE_EOF	Attempt to set the file access pointer beyond the end of the file
    MEMORY_DISCARDED	Error locating the data associated with the file_handle

 ***************************************************************************/
 STATUS APIFMSeek (FM_FILE *file_handle, LONG offset, FM_SEEK_ORIGIN origin);



/***************************************************************************
 Function Name  : APIFMInitRomFiles 
 Description    : APIFMInitRomFiles () Initialises the ROM files in the File Manager.

***    Note (9 Sept 2005)
***    APIFMInitRomFiles(const FAT*) was previously named FMInit(const FAT*)

                  
 Pre            : FM initialised
 Post           : 
 Parameters:    : 
    ROMFiles	const FAT*	in	Reference to the ROM files

 Global Effects : 
    APIFMInitRomFiles() transfers the ROM files (referenced by ROM_Files) from 
    non-volatile ROM memory to RAM cache. The ROM files are present in the STB 
    image (and are not the same as the FLASH file which may reside in the FFS). 
    The input parameter (const FAT*) ROM_Files references an array of files stored 
    in ROM. InitialiseCMM() and FMInit()are called before APIFMInitRomFiles().
    For each file in the array of files at ROMFiles, the function APIFMInitRomFiles() 
    firstly calls APIFMOpen() to create a RAM cache file, then calls APIFMWrite() 
    to write the ROM file to a RAM cache file and then finally calls APIFMClose().

 Returns:       :
    OK	Successful return
    ERR_FILE_HANDLE_INVALID	Unable to create a new FFS Flash file
    ERR_FILE_NO_MEMORY	Unable to allocate memory
    ERR_FILE_HANDLE_INVALID	The file_handle is invalid and is not associated 
            ith an open file.
    MEMORY_DISCARDED	Error locating the data associated with the file_handle

 ***************************************************************************/
 STATUS APIFMInitRomFiles (const FAT *ROMFiles);

}
#endif/*(defined(ST20ICC) && defined(__cplusplus)) || (!defined (ST20ICC))*/

#endif  /* _FM_H_ */
