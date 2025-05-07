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
*  File Name           :    ffs_int.h
*  Author              :    Luc Kennedy-Lamb
*  Creation Date       :    Thu 11 August 2005
*
*  Description         :    Flashing Filing System Internal API
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*
* $Revision:   1.0  $$Author:   prakashk  $$Date:   Nov 02 2006 12:35:30  $
*
******************************************************************************/

#ifdef FFS_USED

#ifndef FFS_INT_H_INCLUDED
#define FFS_INT_H_INCLUDED

#ifdef __cplusplus
extern "C" {
#endif

/******************************************
 *
 * Debug Support
 *
 ******************************************/


#ifdef FFS_DEBUG

/* Debug versions */
#define FFS_APIENTER(text)              { ffs_DebugLog text ; ffs_DebugAPICount(1); }
#define FFS_APIEXIT(text)               { ffs_DebugAPICount(-1); ffs_DebugLog text ; }
#define FFS_CUT_LOG(text)                 ffs_DebugLog text /* Added for C-unit Testcase validation */
#define FFS_LOG(text)                     ffs_DebugLog text
#else /* FFS_DEBUG */

/* Non-debug version */
#define FFS_APIENTER(text)
#define FFS_APIEXIT(text)
#define FFS_CUT_LOG(text)
#define FFS_LOG(text)
#endif /* FFS_DEBUG */

/******************************************
 *
 * Constants and Types
 *
 ******************************************/

/* The maximum number range for file IDs is 65536 (based on the USHORT). */
#define FFS_MAX_NUM_FILE_IDS            0x10000

/* Number of queue post retries in the event of a failure. */
#define FFS_NUM_POST_RETRIES            20

/* The delay, in ticks, between queue post retries. */
#define FFS_POST_RETRY_DELAY            50

/* Enumeration of public API operations.
 * These constants are used as the message event and as an index into
 * the mutex array. */
typedef enum
{
    eFFS_OPEN = 0,
    eFFS_READ,
    eFFS_WRITE,
    eFFS_DELETE_FILE,
    eFFS_DELETE_DIR,
    eFFS_FORMAT,
    eFFS_GET_FILE_INFO,
    eFFS_GET_FILE_SIZE,
     eFFS_GET_ALL_ACTIVE_FILE_INFO,
    eFFS_NUM_OPERATIONS

} FFS_OPERATION;

typedef enum
{
    /* get the size of current reserved sector */
    FFS_GET_CURRENT_RESERVED_SECTOR_SIZE = 0,
    /* get the size of next avaialble sector to be reserved */
    FFS_GET_NEXT_RESERVED_SECTOR_SIZE
} FFS_SECTOR_PLACEMENT;

/* Posted event payload structures (never > 64 bytes) */

/* Open event */
typedef struct ffs_event_struct_open
{
    FFS_OPERATION operation;
    UBYTE *filename;
    ULONG length;
    BOOLEAN create;
    USHORT *file_id;
    FFS_ERROR *ret;

} FFS_EVENT_STRUCT_OPEN;

/* Read event */
typedef struct ffs_event_struct_read
{
    FFS_OPERATION operation;
    USHORT file_id;
    UBYTE *buffer;
    ULONG offset;
    ULONG  * length; /* nazeel: modified */
    FFS_ERROR *ret;

} FFS_EVENT_STRUCT_READ;

/* Write event */
typedef struct ffs_event_struct_write
{
    FFS_OPERATION operation;
    USHORT file_id;
    UBYTE *buffer;
    ULONG offset;
    ULONG length;
    FFS_ERROR *ret; /* added by nazeel to get ret value if   write is synchronous */

} FFS_EVENT_STRUCT_WRITE;

/* Delete event */
typedef struct ffs_event_struct_delete
{
    FFS_OPERATION operation;
    UBYTE *filename;
    FFS_ERROR *ret;
} FFS_EVENT_STRUCT_DELETE;

/* Delete event */
typedef struct ffs_event_struct_delete_dir
{
    FFS_OPERATION operation;
    UBYTE *dirname;
    FFS_ERROR *ret;
} FFS_EVENT_STRUCT_DELETE_DIR;

/* Format event */
typedef struct ffs_event_struct_format
{
    FFS_OPERATION operation;
    FFS_ERROR *ret;

} FFS_EVENT_STRUCT_FORMAT;

/* Get File Info event */
typedef struct ffs_event_struct_get_file_info
{
    FFS_OPERATION operation;
    UBYTE *filename;
    USHORT *p_file_id;
    ULONG *p_file_size;
    FFS_ERROR *ret;

} FFS_EVENT_STRUCT_GET_FILE_INFO;

/* Get File Size event */
typedef struct ffs_event_struct_get_file_size
{
    FFS_OPERATION operation;
    USHORT file_id;
    ULONG *p_file_size;
    FFS_ERROR *ret;

} FFS_EVENT_STRUCT_GET_FILE_SIZE;


/* Delete event */
typedef struct ffs_event_struct_get_all_active_file_info
{
    FFS_OPERATION operation;
    FFS_ACTIVE_FILES_INFO *p_active_file_info;
    FFS_ERROR *ret;
    ULONG *ffs_no_of_active_files;
    UBYTE *dirname;
} FFS_EVENT_STRUCT_GET_ALL_ACTIVE_FILE_INFO;


/* Unionized event structure. */
typedef union ffs_event_struct
{
    FFS_OPERATION operation;
    FFS_EVENT_STRUCT_OPEN open;
    FFS_EVENT_STRUCT_READ read;
    FFS_EVENT_STRUCT_WRITE write;
    FFS_EVENT_STRUCT_DELETE delete_file;
    FFS_EVENT_STRUCT_DELETE_DIR delete_dir;
    FFS_EVENT_STRUCT_FORMAT format;
    FFS_EVENT_STRUCT_GET_FILE_INFO get_file_info;
    FFS_EVENT_STRUCT_GET_FILE_SIZE get_file_size;
    FFS_EVENT_STRUCT_GET_ALL_ACTIVE_FILE_INFO get_all_active_file_info;

} FFS_EVENT_STRUCT;


/* The FFS signture is found inside the Volume Journal at the beginning of
 * every FFS volume. */
#define FFS_SIGNATURE                   "NDS-FFS" /* Includes null terminator */
#define FFS_SIGNATURE_LENGTH            8

/* The volume design version for compatibility */
#ifdef FFS_CRC_ENABLED
#define FFS_VOLUME_VERSION              2
#define	FFS_INVALID_CHECKSUM			0xFFFFFFFF
#else
#define FFS_VOLUME_VERSION              1
#define	FFS_INVALID_CHECKSUM			0xFF
#endif

/* Journal types */
typedef enum
{
    FFS_JTYPE_DELETED_FILE = 0x00,
    FFS_JTYPE_VOLUME,
    FFS_JTYPE_FILE_DATA,
    FFS_JTYPE_COMPACT_FILE_DATA,
    FFS_JTYPE_PADDING_1BYTE,
    FFS_JTYPE_PADDING_MULTIBYTE,
    FFS_JTYPE_FILE = 0xFF

} FFS_JOURNAL_TYPE;


/* The Volume Journal is used at the start of each FFS volume. */
typedef struct ffs_volume_journal
{
    UBYTE journal_type;
    UBYTE signature[FFS_SIGNATURE_LENGTH];
    UBYTE version;
    ULONG generation_number;
    ULONG size;                     /* Byte size of the volume */
    ULONG consolidation_position;   /* The last journal write position after
                                     * this volume was consolidated/formatted */
    UBYTE validated;                /* Must be the last item in the structure
                                     * to ensure it serves as a write validated
                                     * flag */

} FFS_VOLUME_JOURNAL;


/* The File Journal marks the creation of a file and defines its length */
typedef struct ffs_file_journal
{
    UBYTE journal_type;

	 #ifdef FFS_CRC_ENABLED
	 	UBYTE reserved_1[3];	/* Added for padding */
	 	ULONG checksum;
	 #else
    UBYTE checksum;
	 #endif /* FFS_CRC_ENABLED */

    USHORT file_id;
	 #ifdef FFS_CRC_ENABLED
	 	UBYTE reserved_2[2];	/* Added for padding */
	 #endif /* FFS_CRC_ENABLED */

    ULONG file_length;  /* Byte length of the file */
    USHORT filename_length;
    UBYTE filename[1];  /* Filename payload may extend several bytes */

} FFS_FILE_JOURNAL;


/* The File Data Journal marks a write operation to a file. */
typedef struct ffs_file_data_journal
{
    UBYTE journal_type;

	 #ifdef FFS_CRC_ENABLED
	 	UBYTE reserved_1[3];	/* Added for padding */
	 	ULONG checksum;
	 #else
    UBYTE checksum;
	 #endif /* FFS_CRC_ENABLED */

    USHORT file_id;
	 #ifdef FFS_CRC_ENABLED
	 	UBYTE reserved_2[2];	/* Added for padding */
	 #endif /* FFS_CRC_ENABLED */

    ULONG offset;
    USHORT data_length;
    UBYTE data[1];   /* Data may extend several bytes */

} FFS_FILE_DATA_JOURNAL;


/* The Compact File Data Journal marks a write operation to a file. */
typedef struct ffs_compact_file_data_journal
{
    UBYTE journal_type;

	 #ifdef FFS_CRC_ENABLED
	 	UBYTE reserved_1[3];	/* Added for padding */
	 	ULONG checksum;
	 #else
    UBYTE checksum;
	 #endif /* FFS_CRC_ENABLED */

    BYTE relative_offset;
    UBYTE data_length;
    UBYTE data[1];   /* Data may extend several bytes */

} FFS_COMPACT_FILE_DATA_JOURNAL;


/* The Padding 1-Byte Journal */
typedef struct ffs_padding_1byte_journal
{
    UBYTE journal_type;

} FFS_PADDING_1BYTE_JOURNAL;


/* The Padding Multi-Byte Journal */
typedef struct ffs_padding_multibyte_journal
{
    UBYTE journal_type;
    UBYTE length;

} FFS_PADDING_MULTIBYTE_JOURNAL;


/* This structure is used to represent any type of journal. */
typedef union ffs_journal
{
    UBYTE journal_type;
    FFS_VOLUME_JOURNAL volume;
    FFS_FILE_JOURNAL file;
    FFS_FILE_DATA_JOURNAL file_data;
    FFS_COMPACT_FILE_DATA_JOURNAL compact_file_data;
    FFS_PADDING_1BYTE_JOURNAL padding_1byte;
    FFS_PADDING_MULTIBYTE_JOURNAL padding_multibyte;

} FFS_JOURNAL;


/* Returns the number of bytes between the address of the two structure members. */
#define FFS_GET_STRUCT_MEMBER_OFFSET(member1, member2)      (((UBYTE*)(member2)) - ((UBYTE*)(member1)))


/* Constants for the bare size of each journal header (excluding any data
 * but including all structure alignment padding up to the data. */
#define FFS_BARE_SIZEOF_VOLUME_HEADER               sizeof(FFS_VOLUME_JOURNAL)
#define FFS_BARE_SIZEOF_FILE_HEADER                 ((size_t)&(((FFS_JOURNAL*)0)->file.filename[0]))
#define FFS_BARE_SIZEOF_FILE_DATA_HEADER            ((size_t)&(((FFS_JOURNAL*)0)->file_data.data[0]))
#define FFS_BARE_SIZEOF_COMPACT_FILE_DATA_HEADER    ((size_t)&(((FFS_JOURNAL*)0)->compact_file_data.data[0]))
#define FFS_BARE_SIZEOF_PADDING_1BYTE_HEADER        1
#define FFS_BARE_SIZEOF_PADDING_MULTIBYTE_HEADER    2

/* Constants for the maximum journal data lengths. */
#define FFS_MAX_FILE_DATA_LENGTH                    0xFFFF
#define FFS_MAX_COMPACT_FILE_DATA_LENGTH            0xFF

/* Constants for the min and max relative file offsets used by
 * compact file data journals. */
#define FFS_COMPACT_FILE_DATA_MAX_OFFSET    127
#define FFS_COMPACT_FILE_DATA_MIN_OFFSET    -128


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
 *  Function Name : ffs_WriteJournal
 *  Description   : Writes a new journal to the end of the journal area.
 *
 *  Arguments In  : header      Pointer to the FFS journal header.
 *                  payload     Pointer to the optional payload data.
 *                              This argument is ignored if the header
 *                              payload_length is 0.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_OUT_OF_SPACE - The journaling area is full and
 *                                         cannot be consolidated.
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *
 ******************************************************************************/
extern FFS_ERROR ffs_WriteJournal(const FFS_JOURNAL *header,
                                  const UBYTE *payload);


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
 *  Modifies      : header_position Stores actual flash position where the file journal starts.
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_PARAMETER    - One or more parameters are wrong.
 *                  FFS_ERR_OUT_OF_SPACE - The journaling area is full and
 *                                         cannot be consolidated.
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *
 ******************************************************************************/
extern FFS_ERROR ffs_WriteFileJournal(const FFS_JOURNAL *header,
                                      const UBYTE *filename, ULONG* header_position);


/****************************************************************************
 *
 *  Function Name : ffs_CreateFile
 *  Description   : Creates a new file in the FFS volume.
 *
 *  Arguments In  : filename    Name of the file.
 *                  file_size   Byte length of the file.
 *
 *  Modifies      : file_id     Receives the file identifier for the file.
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_PARAMETER - One or more invalid parameters
 *                  FFS_ERR_OUT_OF_SPACE - No space in FFS for this file.
 *                  FFS_ERR_FILE_EXISTS - File with this name already exists.
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *
 ******************************************************************************/
extern FFS_ERROR ffs_CreateFile(const UBYTE *filename, const ULONG file_size,
                                USHORT *file_id);


/****************************************************************************
 *
 *  Function Name : ffs_DeleteFile
 *  Description   : Deletes a file from the FFS volume.
 *
 *  Arguments In  : filename    Name of the file.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FILE_NOT_FOUND - File does not exist.
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *
 ******************************************************************************/
extern FFS_ERROR ffs_DeleteFile(const UBYTE *filename);


/****************************************************************************
 *
 *  Function Name : ffs_DeleteDir
 *  Description   : Deletes a file from the FFS volume.
 *
 *  Arguments In  : filename    Name of the file.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FILE_NOT_FOUND - File does not exist.
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *
 ******************************************************************************/
extern FFS_ERROR ffs_DeleteDir(const UBYTE *dirname);


/****************************************************************************
 *
 *  Function Name : ffs_Format
 *  Description   : Formats the FFS volume.  All existing files are lost.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *
 ******************************************************************************/
extern FFS_ERROR ffs_Format(void);


/****************************************************************************
 *
 *  Function Name : ffs_Consolidate
 *  Description   : Performs a consolidation of the FFS volume, discarding any
 *                  redundant data.
 *
 *  Arguments In  : forced      If TRUE, the consolidation is forced, despite
 *                              of whether it needs to be done or not.
 *                              If FALSE, the consolidation is only performed
 *                              if necessary.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *
 ******************************************************************************/
extern FFS_ERROR ffs_Consolidate(BOOLEAN forced);


/****************************************************************************
 *
 *  Function Name : ffs_FindFile
 *  Description   : Finds a file journal entry and returns information
 *                  on the file.  This function call be called repeatedly to
 *                  get information on all files inside the FFS volume.
 *
 *  Arguments In  : first           If TRUE, it finds the first file in the
 *                                  FFS volume.  If FALSE is returns the next
 *                                  file since the last call to ffs_FindFile().
 *
 *  Modifies      : filename        Receives the filename
 *                  file_id         Receives the file_id
 *                  file_size       Receives the file size
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_END_OF_FILE - no [more] files.
 *
 ******************************************************************************/
extern FFS_ERROR ffs_FindFile(const UBYTE *filename, const USHORT *file_id,
                              const USHORT *file_size, const BOOLEAN first);


/****************************************************************************
 *
 *  Function Name : ffs_GetFileInfo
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
extern FFS_ERROR ffs_GetFileInfo(const UBYTE *filename, USHORT *file_id,
                                 ULONG *file_size);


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
 *
 ******************************************************************************/
extern FFS_ERROR ffs_ReadFile(const USHORT file_id, const ULONG offset,
                              UBYTE *data, const ULONG length);


/****************************************************************************
 *
 *  Function Name : ffs_WriteFile
 *  Description   : Writes a block of data to a file.
 *
 *                  If the macro FFS_REMOVE_DUPLICATE_BYTE_WRITES is defined
 *                  then the data being written is first compared with the
 *                  current file data.  Duplicate data (whereever possible)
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
 *
 ******************************************************************************/
extern FFS_ERROR ffs_WriteFile(const USHORT file_id, const ULONG offset,
                               const UBYTE *data, const ULONG length);


/****************************************************************************
 *
 *  Function Name : ffs_GetFileSize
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
extern FFS_ERROR ffs_GetFileSize(const USHORT file_id, ULONG *file_size);

/****************************************************************************
 *
 *  Function Name : ffs_GetAllActiveFileInfo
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

extern FFS_ERROR ffs_GetAllActiveFileInfo(FFS_EVENT_STRUCT_GET_ALL_ACTIVE_FILE_INFO *active_file_info);

/****************************************************************************
 *
 *  Function Name : ffs_CalcChecksum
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
#ifdef FFS_CRC_ENABLED
extern ULONG ffs_CalcChecksum(const void *payload1, const ULONG length1,
                              const void *payload2, const ULONG length2);
#else

extern UBYTE ffs_CalcChecksum(const void *payload1, const ULONG length1,
                              const void *payload2, const ULONG length2);
#endif

/****************************************************************************
 *
 *  Function Name : ffs_VerifyChecksum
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
extern BOOLEAN ffs_VerifyChecksum(FFS_JOURNAL *header);


/****************************************************************************
 *
 *  Function Name : ffs_SetFlashDescriptor
 *  Description   : Saves the address of the flash descriptor table for
 *                  future reference.
 *
 *  Arguments In  : flash_descp_p   Pointer to the descriptor table.
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
extern void ffs_SetFlashDescriptor(FLASH_FILE_DESCP *flash_descp_p);


/****************************************************************************
 *
 *  Function Name : ffs_SaveFlashDescriptor
 *  Description   : Gets the address of the flash descriptor table for
 *                  future reference.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : Pointer to the descriptor table.
 *
 ******************************************************************************/
extern FLASH_FILE_DESCP *ffs_GetFlashDescriptor(void);


/****************************************************************************
 *
 *  Function Name : ffs_SetFFSVolumeBaseFlashSector
 *  Description   : Sets the base flash sector for the start of the FFS volume.
 *                  Any of the sectors can be used as the start position of
 *                  a FFS volume.
 *
 *  Arguments In  : sector      The sector number (0 based index)
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
extern void ffs_SetFFSVolumeBaseFlashSector(USHORT sector);


/****************************************************************************
 *
 *  Function Name : ffs_GetFFSVolumeBaseFlashSector
 *  Description   : Gets the base flash sector for the start of the FFS volume.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : The base flash sector index.
 *
 ******************************************************************************/
extern USHORT ffs_GetFFSVolumeBaseFlashSector(void);


/****************************************************************************
 *
 *  Function Name : ffs_SetFFSVolumeSize
 *  Description   : Sets the FFS volume size.
 *
 *  Arguments In  : size        The byte size of the FFS volume.
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
extern void ffs_SetFFSVolumeSize(ULONG size);


/****************************************************************************
 *
 *  Function Name : ffs_GetFFSVolumeSize
 *  Description   : Gets the FFS volume size.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : The byte size of the FFS volume.
 *
 ******************************************************************************/
extern ULONG ffs_GetFFSVolumeSize(void);


/****************************************************************************
 *
 *  Function Name : ffs_SetJournalWritePosition
 *  Description   : Sets the write position inside the FFS volume.
 *                  The write position is a virtual address inside the
 *                  FFS volume starting at 0.
 *
 *  Arguments In  : position        The new write position.
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
extern void ffs_SetJournalWritePosition(ULONG position);


/****************************************************************************
 *
 *  Function Name : ffs_GetJournalWritePosition
 *  Description   : Gets the write position inside the FFS volume.
 *                  The write position is a virtual address inside the
 *                  FFS volume starting at 0.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : The current write position.
 *
 ******************************************************************************/
extern ULONG ffs_GetJournalWritePosition(void);


/****************************************************************************
 *
 *  Function Name : ffs_GetJournalReadPosition
 *  Description   : Gets the current journal read position inside the
 *                  FFS volume.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : The journal read position.
 *
 ******************************************************************************/
extern ULONG ffs_GetJournalReadPosition(void);


/****************************************************************************
 *
 *  Function Name : ffs_SetJournalReadPosition
 *  Description   : Sets the current journal read position inside the
 *                  FFS volume.
 *
 *  Arguments In  : position        The new journal read position.
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
extern void ffs_SetJournalReadPosition(ULONG position);


/****************************************************************************
 *
 *  Function Name : ffs_FileIDClearAll
 *  Description   : Clears the bitmap table of used file IDs.  This is called
 *                  on initialisation and during a volume format.
 *
 *  Arguments In  : reset_page      If TRUE then the 'page' that the file_id
 *                                  bitmap is reset to page 0.  Typically
 *                                  called by the ffs_Format() function.
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
extern void ffs_FileIDClearAll(BOOLEAN reset_page);


/****************************************************************************
 *
 *  Function Name : ffs_FileIDSetState
 *  Description   : Sets the used state of a file_id.
 *
 *  Arguments In  : file_id         File identifier.
 *                  is_used         The used state.
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
extern void ffs_FileIDSetState(USHORT file_id, BOOLEAN is_used);


/****************************************************************************
 *
 *  Function Name : ffs_FileIDGetFree
 *  Description   : Gets the next free file ID.
 *                  Called from ffs_CreateFile() when assigning a new file_id.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : File indentifier or 0 if none available.
 *
 ******************************************************************************/
extern USHORT ffs_FileIDGetFree(void);


/****************************************************************************
 *
 *  Function Name : ffs_ResetConsolidationRequirements
 *  Description   : Resets the consolidation requirements to 0 bytes.
 *                  This function is called just before a parsing of the
 *                  journals which accumulates the consolidation requirements.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
extern void ffs_ResetConsolidationRequirements(void);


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
extern FFS_ERROR ffs_CheckSpace(ULONG journal_length,
                                ULONG consolidation_length);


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
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
extern void ffs_AddConsolidationRequirement(ULONG length);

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

extern void ffs_SubstractConsolidationRequirement(ULONG length);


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
extern ULONG ffs_CalcConsolidationRequirement(const UBYTE *filename,
                                              const ULONG file_size);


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
extern FFS_JOURNAL *ffs_ReadJournal(BOOLEAN first);


/****************************************************************************
 *
 *  Function Name : ffs_ParseVolume
 *  Description   : Parses the FFS volume.  This function is called to
 *                  mount a volume ready for read/write access.  It is called
 *                  during initialisation of existing volumes and after
 *                  a format operation.
 *                  All journals are read to do the following:
 *                      1. Find the highest used file_id.
 *                      2. Find the next volume write position.
 *                      3. Calculate the consolidation area size.
 *                      4. Erase any data not associated with the volume.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_FLASH_FAILED - Flash device failed.
 *
 ******************************************************************************/
extern FFS_ERROR ffs_ParseVolume(void);


/****************************************************************************
 *
 *  Function Name : ffs_MapVolumePositionToAddress
 *  Description   : Maps a volume position to a physical flash address.
 *
 *  Arguments In  : position            Volume position (0 based index)
 *
 *  Modifies      :
 *
 *  Returns       : Flash memory pointer
 *                  or NULL if position is out of range.
 *
 ******************************************************************************/
extern void *ffs_MapVolumePositionToAddress(ULONG position);


/****************************************************************************
 *
 *  Function Name : ffs_GetSectorBaseAddress
 *  Description   : Gets the base address of the flash sector that contains
 *                  the specified address.
 *
 *  Arguments In  : position            Volume position (0 based index)
 *
 *  Modifies      :
 *
 *  Returns       : Flash memory pointer
 *                  or NULL if position is out of range.
 *
 ******************************************************************************/
extern void *ffs_GetSectorBaseAddress(void *address);


/****************************************************************************
 *
 *  Function Name : ffs_GetBytesToNextSectorWrap
 *  Description   : Gets the number of bytes from the specified position
 *                  to the next flash sector wrap.  Flash sector wraps
 *                  occur at the next sector which is not in contiguous memory
 *                  with the current sector.
 *
 *  Arguments In  : from_position       The position to measure from.
 *
 *  Modifies      :
 *
 *  Returns       : Number of bytes or 0 if no more bytes after the specified
 *                  address.
 *
 ******************************************************************************/
extern ULONG ffs_GetBytesToNextSectorWrap(ULONG from_position);


/****************************************************************************
 *
 *  Function Name : ffs_GetBytesToNextSector
 *  Description   : Gets the number of bytes from the specified position
 *                  to the next flash sector.  The sector may be or may not be
 *                  contiguous in memory.
 *
 *  Arguments In  : from_position       The position to measure from.
 *
 *  Modifies      :
 *
 *  Returns       : Number of bytes.
 *
 ******************************************************************************/
extern ULONG ffs_GetBytesToNextSector(ULONG from_position);


/****************************************************************************
 *
 *  Function Name : ffs_GetMappedSectorIndex
 *  Description   : Maps the volume sector index to a physical flash sector
 *                  index.
 *
 *  Arguments In  : sector      Volume sector index.
 *
 *  Modifies      :
 *
 *  Returns       : Physical flash sector index.
 *
 ******************************************************************************/
extern USHORT ffs_GetMappedSectorIndex(USHORT sector);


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
extern FFS_ERROR ffs_WriteAppendData(const void *data, const ULONG length);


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
extern FFS_ERROR ffs_WriteAbsData(const ULONG position, const void *data, const ULONG length);


#ifdef FFS_DEBUG
/****************************************************************************
 *
 *  Function Name : ffs_DebugLog
 *  Description   : Outputs a debug log message
 *
 *  Arguments In  : message     The message string to log.
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
extern void ffs_DebugLog(const char *message, ...);

/****************************************************************************
 *
 *  Function Name : ffs_DebugAPICount
 *  Description   : Increments or decrements the API nested level count.
 *
 *  Arguments In  : count       Either +1 or -1 depending on entry or exit from
 *                              an API function.
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
extern void ffs_DebugAPICount(LONG count);
#endif /* FFS_DEBUG */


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
extern ULONG ffs_GetJournalLength(const FFS_JOURNAL *header);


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
extern USHORT ffs_GetLastReadFileID(void);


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
extern ULONG ffs_GetLastReadDataOffset(void);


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
extern void ffs_SetLastWrittenFileID(USHORT file_id, ULONG offset);


/****************************************************************************
 *
 *  Function Name : ffs_GetSectorSize
 *  Description   : Gets the byte size of a flash sector.
 *
 *  Arguments In  : sector_address      Base address of the flash sector.
 *
 *  Modifies      :
 *
 *  Returns       : Byte size of the sector or 0 on error.
 *
 ******************************************************************************/
extern ULONG ffs_GetSectorSize(void *sector_address);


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
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
extern void ffs_SetConsolidationOverhead(ULONG overhead_bytes);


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
extern ULONG ffs_GetConsolidationOverhead(void);


/****************************************************************************
 *
 *  Function Name : ffs_WaitOnMutex
 *  Description   : Waits on the specified mutex until it becomes available.
 *
 *  Arguments In  : operation   FFS API operation constant.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK          Success
 *                  FFS_ERR_TIMEOUT     Timeout on mutex
 *
 ******************************************************************************/
extern FFS_ERROR ffs_WaitOnMutex(const FFS_OPERATION operation);


/****************************************************************************
 *
 *  Function Name : ffs_ReleaseMutex
 *  Description   : Releases the specified mutex allowing a waiting mutex
 *                  caller to run.
 *
 *  Arguments In  : operation   FFS API operation constant.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK          Success
 *                  FFS_ERR_TIMEOUT     Timeout on mutex
 *
 ******************************************************************************/
extern FFS_ERROR ffs_ReleaseMutex(const FFS_OPERATION operation);


/****************************************************************************
 *
 *  Function Name : ffs_WaitOnReturnMutex
 *  Description   : Waits on the specified mutex until it becomes available.
 *                  Used for blocking a public API caller until the return
 *                  code is available.
 *
 *  Arguments In  : operation   FFS API operation constant.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK          Success
 *                  FFS_ERR_TIMEOUT     Timeout on mutex
 *
 ******************************************************************************/
extern FFS_ERROR ffs_WaitOnReturnMutex(const FFS_OPERATION operation);


/****************************************************************************
 *
 *  Function Name : ffs_ReleaseReturnMutex
 *  Description   : Releases the specified mutex allowing a waiting mutex
 *                  caller to run.
 *                  Used for unblocking a public API caller when the return
 *                  code is available.
 *
 *  Arguments In  : operation   FFS API operation constant.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK          Success
 *                  FFS_ERR_TIMEOUT     Timeout on mutex
 *
 ******************************************************************************/
extern FFS_ERROR ffs_ReleaseReturnMutex(const FFS_OPERATION operation);


/****************************************************************************
 *
 *  Function Name : ffs_WriteCache
 *  Description   : Copies a block of data to the write cache and then posts
 *                  the write operation event to the FFS task.
 *
 *                  This ensures that writes are asynchronous.
 *
 *                  If the write cache is full, this function will block for
 *                  some time (?) waiting for space to appear.
 *
 *                  This function is called by the public API function
 *                  FFS_WriteFile().
 *
 *  Arguments In  : file_id         File identifier.
 *                  offset          The byte offset into the file
 *                  length          The length of the block.
 *                  data            File data.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_OUT_OF_SPACE - Cache full after timed wait.
 *
 ******************************************************************************/
extern FFS_ERROR ffs_WriteCache(const USHORT file_id, const ULONG offset,
                                const UBYTE *data, const ULONG length);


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
extern ULONG ffs_GetReservedConsolidationPositionStart(void);


/****************************************************************************
 *
 *  Function Name : ffs_PostOperation
 *  Description   : Posts an operation event to the FFS task.
 *
 *  Arguments In  : ptr             Pointer to the event structure.
 *                  length          Byte length of the structure.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_TIMEOUT - Queue full for too long.
 *
 ******************************************************************************/
extern FFS_ERROR ffs_PostOperation(void *ptr, UBYTE length);


/****************************************************************************
 *
 *  Function Name : ffs_SyncPostOperation
 *  Description   : Posts an operation event to the FFS task synchronously.
 *                  This function does not return until the FFS task has
 *                  processed the operation and provided a return value
 *                  in the operational structure.
 *
 *  Arguments In  : ptr             Pointer to the event structure.
 *                  length          Byte length of the structure.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_TIMEOUT - Queue full for too long.
 *
 ******************************************************************************/
extern FFS_ERROR ffs_SyncPostOperation(void *ptr, UBYTE length);


/****************************************************************************
 *
 *  Function Name : ffs_AdvanceCacheWritePos
 *  Description   : Advances the cache write position by a number of
 *                  bytes.  Wraps in the cache buffer are handled automatically.
 *
 *                  This function is called after data has been written into
 *                  the cache.
 *
 *  Arguments In  : byte_length     The number of bytes to advance.
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
extern void ffs_AdvanceCacheWritePos(ULONG byte_length);


/****************************************************************************
 *
 *  Function Name : ffs_AdvanceCacheReadPos
 *  Description   : Advances the cache read position by a number of
 *                  bytes.  Wraps in the cache buffer are handled automatically.
 *
 *                  This function is called after data has been read from
 *                  the cache.
 *
 *  Arguments In  : byte_length     The number of bytes to advance.
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
extern void ffs_AdvanceCacheReadPos(ULONG byte_length);


/****************************************************************************
 *
 *  Function Name : ffs_SetFlashFailureFlag
 *  Description   : Sets the flag indicating a flash device failure.
 *                  Once set, this flag can never be reset and the FFS
 *                  volume becomes read-only.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
extern void ffs_SetFlashDeviceFailureFlag(void);


/****************************************************************************
 *
 *  Function Name : ffs_GetFlashFailureFlag
 *  Description   : Gets the state of the flash device.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : TRUE  - if the flash device is working correctly.
 *                  FALSE - if the flash device has shown a problem with
 *                          programming or erasure.
 *
 ******************************************************************************/
extern BOOLEAN ffs_GetFlashDeviceFailureFlag(void);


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
extern UBYTE *ffs_GetWorkingBuffer(USHORT *length);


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
extern void ffs_ReleaseWorkingBuffer(UBYTE *buffer);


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
extern BOOLEAN ffs_ConsolidationPerformedFlag(void);


/****************************************************************************
 *
 *  Function Name : ffs_ResetConsolidationPerformedFlag
 *  Description   : Resets the flag to FALSE so it be later tested by a call
 *                  to ffs_ConsolidationPerformedFlag().
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
extern void ffs_ResetConsolidationPerformedFlag(void);

/****************************************************************************
 *
 *  Function Name : ffs_InitWriteCache
 *  Description   : Initialises the write cache sub-component.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/
extern void ffs_InitWriteCache(void);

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
extern USHORT ffs_GetConsolidatedSectorsCount(void);

#ifdef FFS_MORE_DEBUGS

/****************************************************************************
 *
 *  Function Name : ffs_dump_entire_content
 *  Description   : To dump the FFS data in error case to analyse the issue
 *                        This should be used only in debug mode (FFS_MORE_DEBUGS)
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/

void ffs_dump_entire_content(void);

/****************************************************************************
 *
 *  Function Name : ffs_MapVolumePositionToRemappedIndex
 *  Description   : To map the position to sector index
 *
 *  Arguments In  : position
 *
 *  Modifies      :
 *
 *  Returns       :
 *
 ******************************************************************************/

int ffs_MapVolumePositionToRemappedIndex(ULONG position);

/****************************************************************************
 *  Function Name : ffs_PrintConsolidationRequirements
 *  Description   : Printing the consolidation requirement
 *
 *  Arguments In  :
 *  Modifies          : File scope consolidation counters.
 *  Returns           :
 ******************************************************************************/

void ffs_PrintConsolidationRequirements(void);

#endif


#ifdef __cplusplus
};
#endif

#endif /* FFS_INT_H_INCLUDED */

#endif /*FFS_USED */
