/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  GirgitManager                                       *
*  Task/Module Name    :  UpdateManager                                       *
*  File Name           :  gimwrapper.h                                        *
*  Author              :  Venkata G                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:         $$Author:             $$Date:                           *
*                                                                             *
******************************************************************************/

#ifndef _GIM_ADAPTER_H_
#define _GIM_ADAPTER_H_

#include "apitype.h"
#include "apixdbg.h"
#include "applog.h"
#include "api_ffs.h"
#include "type.h"
#include "resourcepool.h"

/*****************************************************************************
*                                Enumerations                                *
******************************************************************************/

/* Function pointer for processing notifications(file/ url) from file system */
typedef GiM_STATUS (*fpFileHandler)(_in_ E_GiM_NOTIFICATION reason,
                                        _in_ ULONG user_handle,
                                        _in_ ULONG payload);

/* Various Data sources...  */
typedef enum
    _E_DATA_SOURCE
    {
        DATA_SOURCE_FLASH,      /* Data source FLASH */
        DATA_SOURCE_FFS,        /* Data source FFS   */
        DATA_SOURCE_RAM,        /* Data source RAM */
        DATA_SOURCE_DSMCC,      /* Data source DSMCC */
        DATA_SOURCE_IP,         /* Data source IP */
        DATA_SOURCE_ARCHIVE,    /* Data source Archive */
        DATA_SOURCE_HDD,    	/* Data source HDD */
        DATA_SOURCE_MHC,    	/* Data source MHC */
        DATA_SOURCE_LAST
    }E_DATA_SOURCE;

/*  File list structue -- Keeps track of list of opened files information*/
typedef struct
    _GiM_FILE_LIST_ENTRY
    {
        struct _GiM_FILE_LIST_ENTRY *next;
        GiM_TAG                     file_handle;    /* Unique identifier for file open request*/
        BOOLEAN                     is_open;
        BOOLEAN                     is_archive;
        UBYTE                      *file_url;       /* file path */
        GiM_TAG                     user_handle;    /* File request Owner */
        fpFileHandler               fpOpenCbk;      /* callbck for file open request */
        UBYTE*                      file_data;      /* file data*/
        ULONG                       file_size;      /* size of  file*/
    }GiM_FILE_LIST_ENTRY;

typedef enum _GiM_FOPEN_SYNC_ASYNC
{
    GiM_FOPEN_SYNC = 0,
    GiM_FOPEN_ASYNC
}GiM_FOPEN_SYNC_ASYNC;

typedef struct _GiM_FILE_DATA
{
    UBYTE *data;
    ULONG size;
}GiM_FILE_DATA;


typedef struct _GiM_NVRAM_THEME_INFO
{
    /* in use bit used as read/write semaphore, checksum used to verify the data integrity */
    UBYTE       _inuse_and_checksum;
    /* Theme ID of currently loaded theme */
    ULONG       theme_id;
    /* Reserved bytes for future use */
    UBYTE       reserved_for_girgit[3];
}GiM_NVRAM_THEME_INFO;

typedef struct _GiM_MHC_APP_INFO
{
    ULONG media_connection;
    UBYTE app_name[32];
    UBYTE start_file_name[255];
    UBYTE app_id;
    USHORT app_root_pid;
    UBYTE max_open_files;
}GiM_MHC_APP_INFO;

typedef struct gim_ffs_file_names
{
	UBYTE file_name[GiM_MAX_FILE_NAME_LENGTH];
} GiM_FFS_FILE_NAMES;

typedef struct gim_ffs_files_info
{
	ULONG no_of_files;
	GiM_FFS_FILE_NAMES *p_file_names;
} GiM_FFS_FILES_INFO;

#define FILE_HANDLE_NULL (-1)

typedef GiM_STATUS (*GiMEventHandlerCbk)(ULONG event,void *payload);

GiM_STATUS GiM_RegisterEventHandlerCallback(GiMEventHandlerCbk cbk);

GiM_STATUS GiM_Malloc(ULONG size, void **ptr);

GiM_STATUS GiM_Realloc(void *src, ULONG size, void **dest);

GiM_STATUS GiM_Free(void **ptr);

GiM_STATUS GiM_MemSize(void *ptr, ULONG *size);

GiM_STATUS GiM_MemSet(void *ptr, ULONG value, ULONG size);

GiM_STATUS GiM_MemCpy(void *dest, const void *src, ULONG length);

GiM_STATUS GiM_StrLen(const UBYTE *string, USHORT *length);

GiM_STATUS GiM_StrCpy(UBYTE *dest, const UBYTE *src);

GiM_STATUS GiM_StrnCpy(UBYTE *dest, const UBYTE *src, USHORT count);

GiM_STATUS GiM_StrCmp(const UBYTE *string1, const UBYTE *string2, BOOLEAN *same);

GiM_STATUS GiM_StrCat(UBYTE *dest, const UBYTE *src);

GiM_STATUS GiM_StrChr(const UBYTE *src,UBYTE chr, UBYTE **dest);

GiM_STATUS GiM_StrrChr(const UBYTE *src,UBYTE chr, UBYTE **dest);

GiM_STATUS GiM_StrStr(const UBYTE *src_str, UBYTE *search_str, UBYTE **dest_str);

GiM_STATUS GiM_GetLinkageService(UBYTE table_type, ULONG linkage_id, GIRGIT_SERVICE_REF *serv_ref);

GiM_STATUS GiM_Tune(GIRGIT_SERVICE_REF *serv_ref);

GiM_STATUS GiM_GetCurrentUTCTimeAsLong(ULONG *ansi_time);

GiM_STATUS GiM_StartTimer(ULONG delay, GiM_TIMER_CALLBACK timer_callback, ULONG *timer_id,TAG user_data);

GiM_STATUS GiM_StopTimer(ULONG timer_id);

GiM_STATUS GiM_SendSelfEvent(ULONG event, void *payload, ULONG payload_length);

GiM_STATUS GiM_GetFlashFileSystem(GiM_FAT** file_system);

GiM_STATUS GiM_GetSystemResolution(E_GiM_RESOLUTION* gim_resolution);

GiM_STATUS GiM_ConvertToGiMResolution(ULONG resolution,E_GiM_RESOLUTION* gim_resolution);

GiM_STATUS GiM_GetSystemLanguage(GiM_ISO639* language);

GiM_STATUS GiM_NvramGetThemeInfo(_out_ void *theme_info);

GiM_STATUS GiM_NvramPutThemeInfo(_in_ void *theme_info);

GiM_STATUS GiM_NvramPutGirgitEMMInfo(_in_ NVRAM_GIRGIT_INFO *girgitInfo, _in_ E_GiM_EMM_CATEGORY emm_category);

GiM_STATUS GiM_NvramGetGirgitEMMInfo(_out_ NVRAM_GIRGIT_INFO *girgitInfo, _in_ E_GiM_EMM_CATEGORY emm_category);

GiM_STATUS GiM_GetSTBOperatingMode(_out_ E_GiM_STB_MODE *stb_mode);

GiM_STATUS GiM_GetOSTime(_out_ ULONG *ticks);

void GiM_ResetSTB(void);

GiM_STATUS GiM_ResetEMMData(E_GiM_EMM_CATEGORY emm_category);

BOOLEAN  GiM_IsDUSavable(void);

USHORT  GiM_GetDUIPDownloadDelayRandamisationWindow(void);

GiM_STATUS GiM_GetSkinSequence(_out_ UBYTE* skin_sequence, _out_ UBYTE* number_of_skins);

ULONG GiM_GetResolutionsToAcquire(void);

GiM_STATUS GiM_GetThemeCatalogGirgitLocators(_out_ GIRGIT_LOCATOR *girgit_locator, _out_ UBYTE *num_locators);

GiM_STATUS GiM_GetLanguagePackCatalogGirgitLocators(_out_ GIRGIT_LOCATOR *girgit_locator, _out_ UBYTE *num_locators);

ULONG GiM_GetSubscriberId(void);

BOOLEAN GiM_IsSITableLoaded(ULONG table_id);

BOOLEAN GiM_GetLanguagePackUpdateFlag(void);

void GiM_SetLanguagePackUpdateFlag(_in_ BOOLEAN flag);

BOOLEAN GiM_IsTunerAvailable(ULONG duration);

void GiM_EnablePVR(BOOLEAN flag);

GiM_STATUS GiM_UnCompressData(UBYTE* dest, ULONG* destLen,UBYTE* source, ULONG sourceLen);

GiM_STATUS GIM_FILESYSTEM_OpenFile_Sync(_in_ const UBYTE *file_path, _in_ UBYTE* file_open_mode,
                            _out_ UBYTE** file_data, _in_out_ ULONG *file_size,_out_ GiM_TAG *objtag);

GiM_STATUS GiM_GetFFSFileList(GiM_FFS_FILES_INFO *files_info);

GiM_STATUS GIM_FILESYSTEM_RemoveFile_Sync(_in_ UBYTE *file_url);

GiM_STATUS GiM_GetNumberOfDURetryCount(_out_ UBYTE *retrycount);


/******************************************************************************
* Function: GIM_FILESYSTEM_WriteFile                                          *
*                                                                             *
* Description: write data  the file specified in file_handle                  *
*                                                                             *
* Returns: GiM_OK    -- File write Succeesfully                               *
*          GiM_ERROR -- Unable to write to file                               *
*                                                                             *
* Parameters:   file_handle             handle to open file                   *
*               offset                    file offset                         *
*               data                    data to write                         *
*               size                    size of data to write                 *
*                                                                             *
******************************************************************************/
GiM_STATUS GIM_FILESYSTEM_WriteFile(_in_ ULONG file_handle, _in_ ULONG offset, _in_ UBYTE *data, _in_ ULONG size);


/******************************************************************************
* Function: GIM_FILESYSTEM_RemoveFile                                         *
*                                                                             *
* Description: Remove the file                                                *
*                                                                             *
* Returns: GiM_OK    -- File removed Succeesfully                             *
*          GiM_ERROR -- Unable to remove file.                                *
*                                                                             *
* Parameters:  file_url  file to remove                                       *
*                                                                             *
******************************************************************************/
GiM_STATUS GIM_FILESYSTEM_RemoveFile(_in_ UBYTE         *file_url,
                                     _in_ ULONG         user_handle,
                                     _in_ fpFileHandler file_handler,
                                     _out_ GiM_TAG*     file_handle);

/******************************************************************************
* Function: GIM_FILESYSTEM_OpenFile                                           *
*                                                                             *
* Description: Places a request to open the file specified in file_url and    *
*   return an identifer for the request.File Open status(success/Failure) is  *
*   notified via the callbck function registered along with this request.     *
*                                                                             *
* Returns: GiM_ASYNCHRONOUS -- File requested Succeesfully                    *
*          GiM_ERROR -- Unable to place a requset for file Open.              *
*                       (Ex: Invalid Url,Invalid Callbak func...etc)          *
*                                                                             *
* Parameters: _in_ UBYTE*             file_url                                *
*             _in_ ULONG              user_handle                             *
*             _in_ GiM_FILE_INFO     *file_info                               *
*             _out_ GiM_TAG*          file_handle                             *
*                                                                             *
******************************************************************************/
GiM_STATUS
    GIM_FILESYSTEM_OpenFile(_in_ UBYTE*             file_url,
                        _in_ UBYTE*          open_mode,
                        _in_ ULONG          file_size,
                        _in_ ULONG              user_handle,
                            _in_ fpFileHandler      file_handler,
                        _out_ GiM_TAG*          file_handle);

/******************************************************************************
* Function: GIM_FILESYSTEM_CloseFile                                          *
*                                                                             *
* Description: Closes the file with the specified file_handle.                *
*   File must be opened by this module for successful closing of file.        *
*                                                                             *
* Returns: None                                                               *
*                                                                             *
* Parameters: _in_ GiM_TAG file_handle                                        *
*                                                                             *
*******************************************************************************/
void
    GIM_FILESYSTEM_CloseFile(_in_ GiM_TAG file_handle);

/******************************************************************************
* Function: GIM_FILESYSTEM_CancelFileRequests                                           *
*                                                                             *
* Description: Cancels all the file requests places by the user having given user_handle    *
*                                                                             *
* Returns: None                                                               *
*                                                                             *
* Parameters:  _in_ ULONG              user_handle                             *
*                                                                             *
******************************************************************************/
void
    GIM_FILESYSTEM_CancelFileRequests(_in_ ULONG user_handle);

/******************************************************************************
* Function: GIM_FILESYSTEM_makeFileURLfromFileName                            *
*                                                                             *
* Description: makes a URL from file name and storage type                    *
*                                                                             *
* Returns: GiM_OK    -- File URL created Success                              *
*          GiM_ERROR -- Unable to create file url                             *
*                                                                             *
* Parameters:  data_source  storage type                                      *
*              file_name    name of the file with string termination          *
*         _out_ file_url    mem allocated string (file_name_len + 10 bytes)   *                                                             *
*                                                                             *
******************************************************************************/
GiM_STATUS GIM_FILESYSTEM_makeFileURLfromFileName(_in_ E_DATA_SOURCE data_source,
                                                  _in_ UBYTE *file_name,
                                                  _out_ UBYTE *file_url);

/******************************************************************************
* Function: FILESYSTEM_Handler                                                *
*                                                                             *
* Description: Handles the file open notifications for the files opened by    *
*   this module and notifies the file open status using the callback          *
*   registered with the request.                                              *
*                                                                             *
* Returns:  GiM_OK  -- If Event is intended for the file requested by GiM     *
*           GiM_ERROR -- If Event is not for the file requested by GiM        *
*                                                                             *
* Parameters: _in_ ULONG event (GiM_EV_FILE_ACQUIRED/GiM_EV_FILE_NOT_ACQUIRED)*
*             _in_ void *payload                                              *
*                                                                             *
*******************************************************************************/
STATUS
    FILESYSTEM_Handler(_in_ ULONG event, _in_ void *payload);

/******************************************************************************
* Function: GIM_FILESYSTEM_GetDataSource                                          *
*                                                                             *
* Description: Gets the Data Source(E_DATA_SOURCE) for the specified file_url *
*                                                                             *
* Returns:  GiM_OK -- Valid file_url                                          *
*           GiM_ERROR -- Invalid file_url. Not able to find data source       *
*                                                                             *
* Parameters: _in_ UBYTE* file_url                                            *
*             _out_ E_DATA_SOURCE* data_source                                *
*                                                                             *
*******************************************************************************/
GiM_STATUS
    GIM_FILESYSTEM_GetDataSource(_in_ UBYTE* file_url,_out_ E_DATA_SOURCE* data_source);

BOOLEAN GIM_FILESYSTEM_isArchive(_in_ GiM_TAG file_handle);

GiM_STATUS GIM_FILESYSTEM_getArchiveFileRoot(_in_ GiM_TAG file_handle, _out_ UBYTE *file_root);

GiM_STATUS GIM_FILESYSTEM_getNumberOfFilesInArchive(_in_ GiM_TAG file_handle, ULONG *num_of_files);

GiM_STATUS GIM_FILESYSTEM_getArchiveFileMembers(_in_ GiM_TAG file_handle, _in_ ULONG num_of_files, _out_ UBYTE **members);

GiM_STATUS GIM_FILESYSTEM_CreateMHCClient(GiM_MHC_APP_INFO *app_info, BOOLEAN tuner_required);

GiM_STATUS GIM_FILESYSTEM_DestroyMHCClient(void);

/******************************************************************************
* Function: GiM_GetResidentThemeCatalogURL                                    *
*                                                                             *
* Description: Gets the path from which assets are to be loaded               *
*                                                                             *
* Returns: Path from which assets are to be fetched default being file:       *
*         In case of EPG RELOAD feature, this path is read from a config file *
*                                                                             *
* Parameters: None                                                            *
*                                                                             *
*******************************************************************************/
UBYTE *GiM_GetResidentThemeCatalogURL(void);

/******************************************************************************
* Function: GiM_HandleBaseThemeLoadFailure                                    *
*                                                                             *
* Description: Displays OSD saying binaries are missing 					  *
*                                                                             *
* Returns:  None															  *
*                                                                             *
* Parameters: None                                							  *
*                                                                             *
*******************************************************************************/
void GiM_HandleBaseThemeLoadFailure(void);

/******************************************************************************
* Function: GiM_GetEPGAssetPlatformId                                    	  *
*                                                                             *
* Description: Gets the platform Id for which resource must be loaded		  *
*                                                                             *
* Returns:  Returns the platform Id defined in macro CLIENT_EPG_ASSET_PLATFORM_ID   *
* if defined or EPG_ASSET_PLATFORM_COMMON otherwise. 							  *
*                                                                             *
* Parameters: None                                							  *
*                                                                             *
*******************************************************************************/
UBYTE GiM_GetEPGAssetPlatformId(void);

#endif

