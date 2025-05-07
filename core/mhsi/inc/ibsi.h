/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :MHSI
*  Task/Module Name    :CC
*  File Name           :ibsi.h
*  Author              :
*  Originated          :01/06/2016
*
*  Description         :Registeration for IBSI updates.
*
******************************************************************************/

#ifndef __INC_IBSI__
#define __INC_IBSI__

typedef enum _IBSI_DB_STATUS
{
        IBSI_DB_OPEN,
        IBSI_DB_CLOSE,
        IBSI_DB_LANG_CHANGE
} IBSI_DB_STATUS;

typedef enum _IBSI_DB_SCHEDULE_STATUS
{
        IBSI_DB_SCHEDULE_COMPLETED,
        IBSI_DB_SCHEDULE_FAILED
} IBSI_DB_SCHEDULE_STATUS;

typedef enum _IBSI_DIR_DB_TYPE
{
    IBSI_DIR_DB_BASIC,
    IBSI_DIR_DB_RMD
} IBSI_DIR_DB_TYPE;

/* These values are directly mapped to the d_usage value coming in directory.db. */
typedef enum _IBSI_RMD_ENC_FILE_TYPE_
{
    IBSI_RMD_ENC_FILE_TYPE_RMD_DB                     = 50,
    IBSI_RMD_ENC_FILE_TYPE_RMD_STRINGS_DB      = 51,
    IBSI_RMD_ENC_FILE_TYPE_ENC_DB                      = 52,
    IBSI_RMD_ENC_FILE_TYPE_GROUP_DB                 = 53,
    IBSI_RMD_ENC_FILE_TYPE_GROUP_STRINGS_DB  = 54,
    IBSI_RMD_ENC_FILE_TYPE_SERVICE_DB               = 55,
    IBSI_RMD_ENC_FILE_TYPE_INVALID                      = 0xFF
} IBSI_RMD_ENC_FILE_TYPE;

typedef void (*IBSIFileStatusCallback)(char *file_name,
                                       char *path,
                                       IBSI_DB_STATUS db_status,
                                       IBSI_DIR_DB_TYPE db_type);

typedef void (*IBSIDBScheduleStatusCallback)( IBSI_DB_SCHEDULE_STATUS DBScheduleStatus,IBSI_DIR_DB_TYPE db_type);


void IBSIAPIRegisterDBStatusHandler(IBSIFileStatusCallback handler);
void IBSIAPIRegisterDBScheduleStatusHandler(IBSIDBScheduleStatusCallback handler);
void IBSI_NotifyDBStatusUpdate(char *file_name, IBSI_DB_STATUS db_status, IBSI_DIR_DB_TYPE db_type);
void IBSI_NotifyDBScheduleStatusUpdate( IBSI_DB_SCHEDULE_STATUS DBScheduleStatus,IBSI_DIR_DB_TYPE db_type);
void IBSIAPICloseDB(const char *file_name, const char *path, IBSI_DIR_DB_TYPE db_category);
void IBSIAPIDBOpened(const char *file_name, const char *path, IBSI_DIR_DB_TYPE db_category);
void RMD_ProcessOpenAck(char *new_dir_name);
void RMD_ProcessCloseAck(char *file_name);
void RMD_GetAccessPath(char* path);
void IBSI_RMD_API_SetPrefferedSiLang(char *lang);
void IBSI_RMD_API_SetDefaultSiLang(char *lang);
/******************************************************************************
 * Function Name : RMD_GetCurrentDirectoryDBName
 ******************************************************************************/
/*!
 * \brief      Interface to get current active RMD DB name. Maximum length of directory db name is
 *             MHSI_MAX_FILE_NAME_LENGTH (128), client should allocate memory & send the same.
 *             Though we have the interface called RMD_GetActiveDirectory this new interface is required
 *             since RMD_GetActiveDirectory interface is written to return old dir name to delete. This new
 *             interface to share the current active dir name from MGW to IPC and other usecases if any.
 *
 * \param[out] current_rmd_dir_name - Currently active rmd directory name
 *
 * \return     None
 *
 * \pre        current_rmd_dir_name is empty.
 *
 * \post       if request executed properly then current_rmd_dir_name will hold current active rmd dir
 *             name.
 *
 *****************************************************************************/
void RMD_GetCurrentDirectoryDBName(char* current_rmd_dir_name);
#ifdef FEATURE_MEDIA_GATEWAY
/******************************************************************************
 * Function Name : RMD_GetCurrentFileListInfo
 *****************************************************************************/
/*!
 * \brief          Interface to get current active RMD DB file list of requested language. Maximum
 *                 number of file list info is MHSI_MAXIMUM_NUMBER_FILES (128), Client should allocate
 *                 & send the same. If DB file for requested language is not available then
 *                 number_of_db_infos_copied will be zero.
 *
 * \param[in]      pref_language - File list information is requested for this preffered language.
*
 * \param[out]     list_info - Information about the list of files collected and to be collected.
 * \param[out]     number_of_db_infos_copied -Number of DBs info are copied in list_info
 *
 * \return         None
 *
 * \pre            list_info is empty.
 * \pre            number_of_db_infos_copied is zero.
 *
 * \post           if request executed properly then list_info will hold current active directory DB file list
 *                 information and number_of_db_infos_copied will hold number of files are copied in
 *                 the list_info.
 *
 *****************************************************************************/
void RMD_GetCurrentFileListInfo(void *list_info, unsigned int *number_of_db_infos_copied,
                unsigned char* pref_language);

/******************************************************************************
 * Function Name : RMD_NotifyDBStatusUpdate
 *****************************************************************************/
/*!
 * \brief          Interface to notifies IBSI client about RMD DB status.
 *
 * \param[in]      box_language - DB status is notified for this language type
*
 * \param[out]     None
 *
 * \return         None
 *
 * \pre            Client don't have update of DB status (box_language type files).
 *
 * \post           if request executed properly then IBSI clients
 *                 holds db(string db files) status.
 *
 *****************************************************************************/
void RMD_NotifyDBStatusUpdate(char* box_language);

#endif

#endif /* __INC_IBSI__ */
