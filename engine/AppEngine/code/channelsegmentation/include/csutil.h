/*           Copyright (c) 2019       : NDS - News Digital Systems            *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Channel Segmentation                                *
*  File Name           :  csutil.h                                            *
*  Author              :  Basavanta                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  channel segmentation utility model                  *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
* 
*                                                                             *
******************************************************************************/
#ifndef _CSUTIL_H_
#define _CSUTIL_H_

#define CS_MAX_FILE_PATH_SIZE (255)

/* Fixed paths expand from the existing storage and filename string literals. */
#define CS_CAMPAIGN_FFS_PATH CA_FFS_SCHEMA CAMPAIGN_BINARY_FILE
#define CS_PROFILE_FFS_PATH CA_FFS_SCHEMA PROFILE_BINARY_FILE

#ifdef FEATURE_TMPFS_SUPPORT
#define CS_CAMPAIGN_RAM_PATH \
    APPENG_MHC_TMPFS_SCHEMA APPENG_MHC_DEFAULT_TMPFS_PATH CAMPAIGN_BINARY_FILE
#define CS_PROFILE_RAM_PATH \
    APPENG_MHC_TMPFS_SCHEMA APPENG_MHC_DEFAULT_TMPFS_PATH PROFILE_BINARY_FILE
#endif

/* Retained for cleanup of module names returned dynamically by MHC. */
void CSUTIL_CreateFileStoragePath(_in_ STORAGE_FILE_SYSTEM_TYPE storage_type,
    _in_ UBYTE *file_name, _out_ UBYTE * src_file_path);

/* Reads a complete nonempty file; file_path is borrowed and never modified.
 * On success the caller owns *file_data and
 * releases it with APPBASE_Free. On failure, supplied outputs are NULL/zero.
 * Output arguments must not hold an allocation requiring preservation. */
STATUS CSUTIL_GetFileData(_in_ const UBYTE *file_path, _out_ UBYTE **file_data, _out_ ULONG *file_data_size);

/* Allocation-free prefix read into caller-owned storage. Reads min(file size,
 * header_capacity) bytes; returns TOTAL file size, not bytes read. Nonempty
 * files shorter than capacity succeed with zero padding; caller validates
 * the minimum header length. Empty files fail. Failures clear supplied outputs.
 * Every successful open is closed; read errors take precedence over close errors. */
STATUS CSUTIL_ReadFileHeader(_in_ const UBYTE *file_path, _out_ UBYTE *header,
    _in_ ULONG header_capacity, _out_ ULONG *file_data_size);

/* Read the stored Campaign's prefix from FFS using the same contract. */
STATUS CSUTIL_GetCampaignFileHeader(_out_ UBYTE *header,
    _in_ ULONG header_capacity, _out_ ULONG *file_data_size);

/* Expression aliases for the full-file reader; each output argument is evaluated
 * once. The caller owns a successful buffer and releases it with APPBASE_Free.
 * Without TMPFS, a NULL path makes RAM loads fail with NOT_OK before file I/O.
 * All aliases follow CSUTIL_GetFileData's failure contract, including clearing
 * the supplied output when the other output argument is NULL. */
#ifdef FEATURE_TMPFS_SUPPORT
#define LOAD_PROFILE_DATA_FROM_RAM(data, size) \
    CSUTIL_GetFileData((const UBYTE *)CS_PROFILE_RAM_PATH, (data), (size))
#define LOAD_CAMPAIGN_DATA_FROM_RAM(data, size) \
    CSUTIL_GetFileData((const UBYTE *)CS_CAMPAIGN_RAM_PATH, (data), (size))
#else
#define LOAD_PROFILE_DATA_FROM_RAM(data, size) \
    CSUTIL_GetFileData((const UBYTE *)NULL, (data), (size))
#define LOAD_CAMPAIGN_DATA_FROM_RAM(data, size) \
    CSUTIL_GetFileData((const UBYTE *)NULL, (data), (size))
#endif
#define LOAD_CAMPAIGN_DATA_FROM_FFS(data, size) \
    CSUTIL_GetFileData((const UBYTE *)CS_CAMPAIGN_FFS_PATH, (data), (size))

#define CSUTIL_HAS_BYTES(data_size, offset, bytes_needed) \
    (((bytes_needed) > (data_size)) ? FALSE : ((offset) <= ((data_size) - (bytes_needed))))

#ifdef CS_DBUG_PRINT_TIMESTAMP
#define PRINT_START_TIMESTAMP(caller) printStartTimestamp(caller)
#define PRINT_END_TIMESTAMP(caller) printEndTimestamp(caller)

static inline void printStartTimestamp(const UBYTE *caller) {
    ULONG ticks = 0;
    APIGetOSTime(&ticks);
    printf("%s: : start ticks 0x%x\n", caller, ticks);
}
static inline void printEndTimestamp(const UBYTE *caller) {
    ULONG ticks = 0;
    APIGetOSTime(&ticks);
    printf("%s: end ticks 0x%x\n", caller, ticks);
}
#else
#define PRINT_START_TIMESTAMP(caller) // Do nothing
#define PRINT_END_TIMESTAMP(caller) // Do nothing
#endif /* CS_DBUG_PRINT_TIMESTAMP */

#endif /*_CSUTIL_H_*/
