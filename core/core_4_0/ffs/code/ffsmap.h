#ifdef FFS_USED

#ifndef FFS_MAP_H_INCLUDED
#define FFS_MAP_H_INCLUDED

#ifdef __cplusplus
extern "C" {
#endif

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

#include "cmi_cmm.h"


/* Intermodule includes */
#include "ffs.h"

/* Intramodule includes */
#include "ffs_int.h"
#include "ffs_cfg.h"
/* #include "ffsramls.h" */

/* The volume design version for compatibility */
#define FFS_VOLUME_V1_VOLUME_VERSION              1

/* The Volume Journal is used at the start of each FFS volume. */
typedef struct ffs_vol_v1_volume_journal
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
} FFS_VOLUME_V1_VOLUME_JOURNAL;

/* The File Journal marks the creation of a file and defines its length */
typedef struct ffs_vol_v1_file_journal
{
	UBYTE journal_type;
    UBYTE checksum;
    USHORT file_id;
    ULONG file_length;  /* Byte length of the file */
    USHORT filename_length;
    UBYTE filename[1];  /* Filename payload may extend several bytes */

} FFS_VOLUME_V1_FILE_JOURNAL;


/* The File Data Journal marks a write operation to a file. */
typedef struct ffs_vol_v1_file_data_journal
{
	UBYTE journal_type;
	UBYTE checksum;
    USHORT file_id;
    ULONG offset;
    USHORT data_length;
    UBYTE data[1];   /* Data may extend several bytes */

} FFS_VOLUME_V1_FILE_DATA_JOURNAL;


/* The Compact File Data Journal marks a write operation to a file. */
typedef struct ffs_vol_v1_compact_file_data_journal
{
	UBYTE journal_type;
	UBYTE checksum;
    BYTE relative_offset;
    UBYTE data_length;
    UBYTE data[1];   /* Data may extend several bytes */

} FFS_VOLUME_V1_COMPACT_FILE_DATA_JOURNAL;


/* The Padding 1-Byte Journal */
typedef struct ffs_vol_v1_padding_1byte_journal
{
	UBYTE journal_type;

} FFS_VOLUME_V1_PADDING_1BYTE_JOURNAL;


/* The Padding Multi-Byte Journal */
typedef struct ffs_vol_v1_padding_multibyte_journal
{
	UBYTE journal_type;
    UBYTE length;

} FFS_VOLUME_V1_PADDING_MULTIBYTE_JOURNAL;


/* This structure is used to represent any type of journal. */
typedef union ffs_vol_v1_journal
{
	UBYTE										journal_type;
    FFS_VOLUME_V1_VOLUME_JOURNAL 				volume;
    FFS_VOLUME_V1_FILE_JOURNAL 					file;
    FFS_VOLUME_V1_FILE_DATA_JOURNAL 			file_data;
    FFS_VOLUME_V1_COMPACT_FILE_DATA_JOURNAL 	compact_file_data;
    FFS_VOLUME_V1_PADDING_1BYTE_JOURNAL 		padding_1byte;
    FFS_VOLUME_V1_PADDING_MULTIBYTE_JOURNAL 	padding_multibyte;

} FFS_VOLUME_V1_JOURNAL;

/* Constants for the bare size of each journal header (excluding any data
 * but including all structure alignment padding up to the data. */
#define FFS_VOLUME_V1_BARE_SIZEOF_VOLUME_HEADER               sizeof(FFS_VOLUME_V1_VOLUME_JOURNAL)
#define FFS_VOLUME_V1_BARE_SIZEOF_FILE_HEADER                 ((size_t)&(((FFS_VOLUME_V1_JOURNAL*)0)->file.filename[0]))
#define FFS_VOLUME_V1_BARE_SIZEOF_FILE_DATA_HEADER            ((size_t)&(((FFS_VOLUME_V1_JOURNAL*)0)->file_data.data[0]))
#define FFS_VOLUME_V1_BARE_SIZEOF_COMPACT_FILE_DATA_HEADER    ((size_t)&(((FFS_VOLUME_V1_JOURNAL*)0)->compact_file_data.data[0]))
#define FFS_VOLUME_V1_BARE_SIZEOF_PADDING_1BYTE_HEADER        1
#define FFS_VOLUME_V1_BARE_SIZEOF_PADDING_MULTIBYTE_HEADER    2

/****************************************************************************
 *
 *  Function Name : FFS_StartMapper
 *  Description   : Start the mapping activity of the Old journals structures to the new one.
 *
 *  Arguments In  :
 *
 *  Modifies      :
 *
 *  Returns       : NONE
 *
 ******************************************************************************/

void FFS_StartMapper(void);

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
BOOLEAN FFS_IsVolumeVersionChanged(void);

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
void ffs_EraseFlashFromPosition(ULONG position);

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
ULONG		ffs_GetVolumeV1JournalLength(const FFS_VOLUME_V1_JOURNAL *header);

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
ULONG		ffs_getVolumeV2RequiredSpace(void);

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
ULONG		ffs_GetMinVolumeV1JournalLength(FFS_VOLUME_V1_JOURNAL *header);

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
BOOLEAN		ffs_VerifyVolumeV1Checksum(FFS_VOLUME_V1_JOURNAL *header);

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
FFS_ERROR	ffs_RemapVolumeV1ToVolumeV2(void);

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
UBYTE 		ffs_CalcVolumeV1Checksum(const void *payload1, const ULONG length1, const void *payload2, const ULONG length2);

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
FFS_ERROR 	ffs_ScanForVolumeV1NextJournal(ULONG *read_pos);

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
FFS_ERROR ffs_GetVolumev1FileSize(const USHORT file_id, ULONG *file_size);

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
FFS_ERROR ffs_ReadVolumeV1File(const USHORT file_id, const ULONG offset, UBYTE *data, const ULONG length);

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
FFS_VOLUME_V1_JOURNAL *ffs_ReadVolumeV1Journal(BOOLEAN first);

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
ULONG ffs_volume1_CalcConsolidationRequirement(const UBYTE *filename, const ULONG file_size);

#ifdef FFS_READ_CACHE_ENABLE

/******************************************
 *
 * Constants and Types
 *
 ******************************************/

#define FFS_VOLUME_V1_INVALID_FILE_JOURNAL_OFFSET         	(0xFFFFFFFE)
#define FFS_VOLUME_V1_INVALID_FIRST_DATA_JOURNAL_OFFSET   	(0xFFFFFFFE)

/* The File Journal marks the creation of a file and defines its length for RAM-Active file List */
typedef struct prev_ffs_active_files_list_file_journal
{
    UBYTE   journal_type;
    UBYTE   checksum;
    USHORT  file_id;
    ULONG   file_length;  /* Byte length of the file */
    USHORT  filename_length;
    UBYTE   filename[FFS_MAX_FILENAME_LENGTH];  /* Filename payload may extend several bytes */

} FFS_VOLUME_V1_ACTIVE_FILES_LIST_FILE_JOURNAL;

typedef struct prev_ffs_active_files_offsets
{
    ULONG   file_journal_offset;
    ULONG   first_data_journal_offset;

} FFS_VOLUME_V1_ACTIVE_FILES_OFFSETS;

typedef struct prev_ffs_active_files_ram_list
{
    MEMORY_TAG                          			next_tag;
    MEMORY_TAG                          			prev_tag;
    FFS_VOLUME_V1_ACTIVE_FILES_OFFSETS            	offset;
    FFS_VOLUME_V1_ACTIVE_FILES_LIST_FILE_JOURNAL  	file_journal;
    /* Donot appened any member here. add it at the top */

} FFS_VOLUME_V1_ACTIVE_FILES_RAM_LIST;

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
FFS_ERROR ffs_VolumeV1FindFileFromActiveList(const USHORT file_id_in, const UBYTE* filename_in, FFS_VOLUME_V1_ACTIVE_FILES_RAM_LIST* file_Info_out, MEMORY_TAG* tag_found_out);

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
FFS_ERROR ffs_VolumeV1IsThisFileHasDataJournal(const USHORT file_id);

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
STATUS ffs_VolumeV1ActiveFileListLink(FFS_VOLUME_V1_ACTIVE_FILES_RAM_LIST* new_file_in, MEMORY_TAG new_tag_in);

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
STATUS ffs_VolumeV1AppendFileInActiveList(const FFS_VOLUME_V1_FILE_JOURNAL* file_jour_in,
                                               const UBYTE *filename_in, const ULONG file_offset_in);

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
STATUS ffs_VolumeV1FlushActiveList(void);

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
FFS_ERROR ffs_VolumeV1SetDataOffsetInActiveList(const USHORT file_id_in, ULONG data_offset_in);

#endif /*FFS_READ_CACHE_ENABLE*/


#ifdef __cplusplus
};
#endif

#endif /* FFS_MAP_H_INCLUDED */

#endif /*FFS_USED */


