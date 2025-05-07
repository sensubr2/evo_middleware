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
*  Task/Module Name    :CC QC interface
*  File Name           :mhsi_cc_qc_interface.c
*  Author              :Pooja S
*  Originated          :21/04/2010
*
*  Description         :Various Interfaces provided by CC to QC for:
*                       Registering the callback for File collection status
*                       Providing the file Details
*                       Releasing the file
*                       Parsing of Directory.db
*
******************************************************************************/
/* ANSI Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <stdbool.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Inc */
#include "system_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "diag_log.h"
#include "systemstring.h"

/* MHSI API Includes  */
#include "apimhsi.h"

/* Inter Module */
#include "mhsi_internal.h"
#include "mhsi_log.h"
#include "mhsi_cfg.h"

/* Intra Module */
#include "mhsi_cc_iftoqc.h"
#include "mhsi_cc_internal.h"
#include "mhsi_cc_utility.h"
#include "mhsi_cc_collection.h"
#include "mhsi_cc_directory_db.h"
#include "mhsi_cc_fmgr_if.h"

/******************************************************************************
 *  Function Name : MHSI_CC_IFToQC_RegisterCallbackForFileUpdation
 *****************************************************************************/
 /*!
 *  \brief          QC will call this CC function to register a callback
                    function to receive the file collection notification.
 *
 *  \param          file_update_callbk_func_ptr - callback to be registered
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_IFToQC_RegisterCallbackForFileUpdation(
                 MHSI_CC_FILE_UPDATION_CALLBACK file_update_callbk_func_ptr)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_IFToQC_RegisterCallbackForFileUpdation");
    MHSI_LOG_FN_ENTRY();

    /* Update the QC callback
     * will be initiated once SDAL updates CC about the
     * file collection status
    */
    MHSI_CC_UpdateMhsi_QCCb(file_update_callbk_func_ptr);

    MHSI_LOG_FN_EXIT(status);

    return(status);
}
/******************************************************************************
 *  Function Name : MHSI_CC_IFToQC_CopyFileToBuffer
 *****************************************************************************/
 /*!
 *  \brief          This function copies a file from the storage type
 *                  specified to the buffer provided by the caller.
 *
 *  \param[in]     file_name - Requested filename
 *  \param[in]     file_size- requeested file size
 *  \param[in]     file_storage_type - storage type of the file
 *  \param[out]    dynamic_schema_ptr - pointer to file in RAM
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_IFToQC_CopyFileToBuffer(MHSI_API_STORAGE_FILE_SYSTEM storage_file_system,
                                                const char* file_name ,
                                                uint32_t file_size,
                                                uint8_t *buffer)
{
    MHSI_INT_STATUS   status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_IFToQC_CopyFileToBuffer");
    MHSI_LOG_FN_ENTRY();

    status = MHSI_CC_FM_CopyFileToBuffer(storage_file_system,
                             file_name,
                             file_size,
                             buffer);

    MHSI_LOG_FN_EXIT(status);

    return(status);
}
/******************************************************************************
 *  Function Name : MHSI_CC_IFToQC_GetFile
 *****************************************************************************/
 /*!
 *  \brief       Query Controller does not know which file is having which day data,
 *               so QC will give the start date and start time to get the file.
 *               In request if the file is compressed CC will decompress the
 *               file and it will provide he file location(path) to QC.
 *               QC will open the file and execute the queries.
 *
 *  \param[in]      mhsi_get_file_info - Input filter criteria. e.g. file type,
 *                                request type, key etc.
 *
 *  \param[out]     file_information - Requested file information.
 *
 *  \return          Returns the status of the request as MHSI_INT_STATUS.
 *                   possible values are
 *                   MHSI_INT_STATUS_OK - Request executed successfully.
 *                   MHSI_INT_STATUS_NOT_OK - Request failed
 *                   MHSI_INT_STATUS_INVALID_PARAMETER - Input parameter 
 *                      not supported.
 *                   MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE - Memory not available.
 *
 *  \pre         MHSI collection is enabled and started
 *
 *  \post        Based on the start and end time the decompressed file name
 *               is proviced
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_IFToQC_GetFile(
                                     const MHSI_CC_GET_FILE* mhsi_get_file_info,
                                     MHSI_CC_FILE_INFO* file_information)
{
    MHSI_INT_STATUS   status = MHSI_INT_STATUS_NOT_OK;
    MHSI_CC_INT_STATE mhsi_current_int_state;

    MHSI_DECLARE_FUNCTION("MHSI_CC_IFToQC_GetFile");
    MHSI_LOG_FN_ENTRY();

    MHSI_CC_GetInternalState(&mhsi_current_int_state);

    /* If MHSI is in stopping state do not give files */
    if((mhsi_current_int_state == MHSI_CC_INT_STATE_STOPPING_SOURCE) ||
       (mhsi_current_int_state == MHSI_CC_INT_STATE_STOPPING_QC_ACCESS) ||
       (mhsi_current_int_state == MHSI_CC_INT_STATE_WAITING_FOR_QC_STOP) ||
       (mhsi_current_int_state == MHSI_CC_INT_STATE_STOPPED))
    {
        status = MHSI_INT_STATUS_NOT_OK;
    }
    else
    {
        MHSI_LOG_INFO1(("mhsi_current_int_state %u Date %u file type %u req type %u",
                         mhsi_current_int_state,
                         mhsi_get_file_info->file_details.date_and_time,
                         mhsi_get_file_info->file_type,
                         mhsi_get_file_info->request_type));

        status = MHSI_CC_Collection_RetrieveFileDetailsReqdByQC(
                                                            mhsi_get_file_info,
                                                            file_information);
        if(status == MHSI_INT_STATUS_OK)
        {
            MHSI_LOG_INFO1(("start %u end %u char set %u file name %s size=%d",
                             file_information->start_date_time,
                             file_information->end_date_time,
                             file_information->char_set,
                             file_information->decompressed_filename,
                             file_information->file_size));
        }
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}

/******************************************************************************
 *  Function Name : MHSI_CC_IFToQC_IsBinXMLSchemaDynamic
 *****************************************************************************/
 /*!
 *  \brief          Given the binXMLschema type, tells if the schema is dynamic or
 *                  not based on the config parameter settings.
 *
 *  \param          file_type - type of binXML schema file
 *
 *  \return         dynamic - true if dynamic, false otherwise
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_IFToQC_IsBinXMLSchemaDynamic(MHSI_INT_FILE_TYPE file_type, bool *dynamic)
{

    MHSI_CFG_INFO information;
    MHSI_INT_STATUS   status = MHSI_INT_STATUS_NOT_OK;


    MHSI_DECLARE_FUNCTION("MHSI_CC_IFToQC_IsBinXMLSchemaDynamic");
    MHSI_LOG_FN_ENTRY();

    if (dynamic !=  NULL)
    {
        *dynamic = false;

        MHSI_CFG_RetrieveInfo(MHSI_CONFIG_GET_FILES_TO_BE_ACQUIRED, &information);

        if (file_type & information.files_to_be_acquired)
        {
            *dynamic = true;
        }

        status = MHSI_INT_STATUS_OK;
    }

    MHSI_LOG_FN_EXIT(status);
    return(status);
}

/******************************************************************************
 *  Function Name : MHSI_CC_IFToQC_ReleaseFile
 *****************************************************************************/
 /*!
 *  \brief          QC will call this CC function to inform CC about the
                    files released, so that CC can delete the same
 *
 *  \param          file_name - File to be releases
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre            MHSI collection has been Stopped
 *                  CC has requested QC to release the files in use
 *
 *  \post           The files released by QC will be deleted
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_IFToQC_ReleaseFile(const char* file_name)
{
    MHSI_INT_STATUS            status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_IFToQC_ReleaseFile");
    MHSI_LOG_FN_ENTRY();

    /* check if the file released by QC is same as requested by CC */
    status = MHSI_CC_Collection_HandleReleaseFile(file_name);

    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_IFToQC_DeleteFile
 *****************************************************************************/
 /*!
 *  \brief          This funtion passes the Delete call to File Manager to
 *                  delete the file requested file. The File type isextracted
 *                  from the config and passed to File manager to delete the
 *                  file
 *
 *  \param          file_name - File to be deleted
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre            Currently this function should be used to delete the file
 *                  when QC Drops teh temporary database. Should not be misused
 *
 *  \post           The file released by QC will be deleted
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_IFToQC_DeleteFile(const char* file_name)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    MHSI_CONFIG_STORAGE_INFO   storage_cfg_info;

    MHSI_DECLARE_FUNCTION("MHSI_CC_IFToQC_DeleteFile");
    MHSI_LOG_FN_ENTRY();

    (void)MHSI_CFG_RetrieveScheduleStorageInfo(MHSI_CFG_STORAGE_INFO_INDX_RAM, &storage_cfg_info);

    switch(storage_cfg_info.file_system)
    {
        case MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE:
        {
            status = MHSI_CC_FM_DeleteFile(MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE, file_name);
        }
        break;
        case MHSI_API_STORAGE_FILE_SYSTEM_BFS:
        {
            status = MHSI_CC_FM_DeleteFile(MHSI_API_STORAGE_FILE_SYSTEM_BFS, file_name);
        }
        break;

        default:
        {
            MHSI_LOG_FATAL(("Storage File SYstem is Wrong: %u", storage_cfg_info.file_system));
        }
        break;
    }

    MHSI_LOG_FN_EXIT(status);
    return (status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_IFToQC_IsSegmentReplacementInProgress
 *****************************************************************************/
 /*!
 *  \brief          This funtion returns the state of segment replacement in CC
 *
 *  \return         Returns the status of the request as bool.
 *                  possible values are
 *                  true - Replacement in progress.
 *                  false - Currently there are no replacement in progress.
 *
 *****************************************************************************/
bool MHSI_CC_IFToQC_IsSegmentReplacementInProgress(void)
{
    bool replace_in_progress;

    MHSI_DECLARE_FUNCTION("MHSI_CC_IFToQC_IsSegmentReplacementInProgress");
    MHSI_LOG_FN_ENTRY();

    replace_in_progress = MHSI_CC_IsSegmentReplacementInProgress();

    MHSI_LOG_FN_EXIT((uint32_t)replace_in_progress);
    return replace_in_progress;
}

/******************************************************************************
*  Function Name : MHSI_CC_IFToQC_GetCurrentPrefLanguage
*****************************************************************************/
/*!
*  \brief          This function gets the current preferred language details
*
*  \param[out]      preferred_lang - language details
*
*****************************************************************************/
void MHSI_CC_IFToQC_GetCurrentPrefLanguage(char* current_preferred_lang)
{
    MHSI_CC_Collection_GetCurrentListPreferredLanguage(current_preferred_lang);

    /* If the language is to be returned as SYSTEMLANG code
       then the code can be placed here */
}

/******************************************************************************
*  Function Name : MHSI_CC_IFToQC_GetPrefLanguage
*****************************************************************************/
/*!
*  \brief          This function gets the current preferred language details
*
*  \param[out]      preferred_lang - language details
*
*****************************************************************************/
void MHSI_CC_IFToQC_GetPrefLanguage(char* current_preferred_lang)
{
    MHSI_CC_GetPrefLanguage(current_preferred_lang);

    /* If the language is to be returned as SYSTEMLANG code
       then the code can be placed here */
}

void MHSI_CC_IFToQC_GetDefaultLanguage(char* default_lang)
{
    MHSI_CC_GetDefaultLanguage(default_lang);

    /* If the language is to be returned as SYSTEMLANG code
       then the code can be placed here */
}

/******************************************************************************
*  Function Name : MHSI_CC_IFToQC_GetPreferredLanguages
*****************************************************************************/
/*!
*  \brief          This function gets the list of preferred languages
*
*  \param[out]      preferred_lang - language details
*
*****************************************************************************/
void MHSI_CC_IFToQC_GetPreferredLanguages(char* preferred_langs)
{
    MHSI_CC_GetSiPreferenceLang(preferred_langs);

    /* If the language is to be returned as SYSTEMLANG code
       then the code can be placed here */
}

#ifdef TEST_QC_INTERFACE
void mhsi_startgetfile(void)
{
    MHSI_INT_STATUS status;
    MHSI_CC_GET_FILE   mhsi_get_file_info;
    MHSI_CC_FILE_INFO file_information;

    MHSI_DECLARE_FUNCTION("mhsi_startgetfile");
    MHSI_LOG_FN_ENTRY();

    mhsi_get_file_info.file_type = MHSI_INT_FILE_TYPE_STRING;
    mhsi_get_file_info.request_type = MHSI_INT_FILE_INFO_BASED_ON_INDEX;
    mhsi_get_file_info.file_details.file_index = 2;

    status = MHSI_CC_IFToQC_GetFile(
                                     &mhsi_get_file_info,
                                     &file_information);

    MHSI_LOG_INFO3(("name: %s", file_information.decompressed_filename));

    MHSI_LOG_INFO3(("storage_type_used: 0x%X file_always_kept_decompressed 0x%X ",
                   file_information.storage_type_used,
                   file_information.file_always_kept_decompressed));

    MHSI_LOG_INFO3(("time: 0x%X 0x%X key: 0x%X 0x%X ",
                   file_information.start_date_time,
                   file_information.end_date_time,
                   file_information.key_start,
                   file_information.key_end));

    MHSI_LOG_FN_EXIT(status);

    return(status);
}
#endif

