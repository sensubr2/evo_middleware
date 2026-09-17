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

void CSUTIL_CreateFileStoragePath(_in_ STORAGE_FILE_SYSTEM_TYPE storage_type,
    _in_ UBYTE *file_name, _out_ UBYTE * src_file_path);

STATUS CSUTIL_GetFileData(_in_ UBYTE *file_path, _out_ UBYTE **file_data, _out_ ULONG *file_data_size);

STATUS CSUTIL_GetProfileFileData(_out_ UBYTE **binary_data, _out_ ULONG *ffs_data_size);

STATUS CSUTIL_GetCampaignFileData(_out_ UBYTE **binary_data, _out_ ULONG *ffs_data_size);

STATUS CSUTIL_GetCampaignFileDataFromRAM(_out_ UBYTE **binary_data, _out_ ULONG *ffs_data_size);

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
