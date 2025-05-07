/*****************************************************************************
* Copyright (c) 2010  : NDS
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        : MHSI
*  Task/Module Name    : MHSI Directory DB
*  File Name           : mhsi_cc_directory_db.h
*  Author              : Pooja S
*  Originated          : 26/05/2010
*
*  Description         : Handles the Directory Db data
*
******************************************************************************/

#ifndef __INC_MHSI_CC_DIRECTORY_DB_HANDLER__
#define __INC_MHSI_CC_DIRECTORY_DB_HANDLER__

/*! \file mhsi_cc_directory_db.h
 *  \brief  Internal header file for Directory.db data handler
 */

#define MHSI_SECONDS_IN_MINUTE       (60U)
#define MHSI_MINUTES_IN_HOUR         (60U)
#define MHSI_SECONDS_IN_HOUR         (MHSI_SECONDS_IN_MINUTE * MHSI_MINUTES_IN_HOUR)


/******************************************************************************
##############################################################
#                               Function prototypes.                          #
##############################################################
******************************************************************************/
/*! \ingroup mhch_cc_directory_db_handler_functions
 * @{
 */
/*! @} */

void MHSI_CC_ResetDirectoryFile(void);

MHSI_INT_STATUS MHSI_CC_AcquireDirectoryDbFile(
                        MHSI_INT_FILE_SOURCE_TYPE directory_db_source_type,
                        MHSI_API_STORAGE_FILE_SYSTEM directory_db_storage_section,
                        bool retain_old_filename);

MHSI_INT_STATUS MHSI_CC_DirectoryFileAcquired(void* payload);

MHSI_INT_STATUS MHSI_CC_DirectoryFileAcquisitionFailed(void* payload);

MHSI_INT_STATUS MHSI_CC_DirectoryFileAcquisitionCancelled(const void* payload);

MHSI_INT_STATUS MHSI_CC_ParseDirectoryDBAndUpdateFileList(
                                MHSI_LIST_INFO* mhsi_file_list,
                                const char* directory_db_storage_filename);

bool MHSI_CC_IsDirectoryDbFileHandle(uint32_t file_handle);

MHSI_INT_STATUS MHSI_CC_CancelDirectoryDbFileAcquisition(bool source_stopped);


MHSI_INT_STATUS MHSI_CC_GetFilePriority(MHSI_CC_FL_FILE_INFO *new_file_node);

MHSI_INT_STATUS MHSI_CC_AddFileNodeToListInOrderByEndDateAndPriority(
                                            MHSI_LIST*           list,
                                            MHSI_CC_FL_FILE_INFO *new_file_node);

bool MHSI_CC_IsDirectoryToBeCollected(void);

MHSI_INT_STATUS MHSI_CC_SelectPrefLang(
                                    char*   pref_lang_list,
                                    char*   db_lang_list,
                                    char*   preferred_lang,
                                    uint8_t num_of_langs_in_db);

MHSI_INT_STATUS MHSI_CC_DirectoryDbMonitor(bool enable);

bool MHSI_CC_IsLangChangeAllowedNow(const char* preferred_si_languages);

void MHSI_CC_GetPrefLanguage(char* pref_language);

void MHSI_CC_SetPrefLanguage(const char* pref_language);

void MHSI_CC_SetDefaultLanguage(void *event_payload);

void MHSI_CC_GetDefaultLanguage(char* default_lang);



#endif /* __INC_MHSI_CC_DIRECTORY_DB_HANDLER__ */

