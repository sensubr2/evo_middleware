/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :MHSI
*  Task/Module Name  :MHSI CC QC Interface
*  File Name         :mhsi_cc_iftoqc.h
*  Author            :Pooja S
*  Originated        :19/04/10
*
*  Description       :Header file for MH.SI component. It exposes
*                     interface between CC and QC .
*
******************************************************************************/
#ifndef __INC_CC_QC_INT_MHSI__
#define __INC_CC_QC_INT_MHSI__

/******************************************************************************
##############################################################
#              Enumerations Section.                         #
##############################################################
******************************************************************************/
/*! \ingroup mhsi_cc_to_qc_enums
 * @{
 */

/*!
 *  \brief  This enumerates the different status for the file to be informed to QC
 */
typedef enum MHSI_CC_FILE_STATUS_TAG
{
    MHSI_CC_FILE_COLLECTION_STATUS_START     = (0x00000000),

    MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED = (0x00000001), /*!< Requested File is Collected */
    MHSI_CC_FILE_COLLECTION_STATUS_UPDATED   = (0x00000002), /*!< Requested File is Updated */
    MHSI_CC_FILE_COLLECTION_STATUS_DELETED   = (0x00000003), /*!< Requested File is Deleted */
    MHSI_CC_FILE_COLLECTION_STATUS_TIME_OUT  = (0x00000004), /*!< Requested File has timed out */

    MHSI_CC_FILE_COLLECTION_STATUS_END       = (0xFFFFFFFF)
}MHSI_CC_FILE_STATUS;

/*!
 *  \brief  This enumerates the various strategies based on which the file can be
 *          request to be retrieved by QC
 */
typedef enum MHSI_INT_GET_FILE_INFO_BASE_ON_TAG
{
    MHSI_INT_FILE_INFO_BASED_ON_START           = (0x00000000),

    MHSI_INT_FILE_INFO_BASED_ON_DATE_TIME       = (0x00000001),
    MHSI_INT_FILE_INFO_BASED_ON_KEY             = (0x00000002), /*!< File to be retrieved based on key value */
    MHSI_INT_FILE_INFO_BASED_ON_INDEX           = (0x00000003), /*!< File to be retrieved based on index value */

    MHSI_INT_FILE_INFO_BASED_ON_END             = (0xFFFFFFFF)
} MHSI_INT_GET_FILE_INFO_BASE_ON;

/*! @} */

/******************************************************************************
##############################################################
#                                  MHSI Typedefs.                              #
##############################################################
******************************************************************************/
/*! \ingroup mhsi_cc_qc_typedefs
 * @{
 */

 /*!
 *  \brief –  Input Details for the file to be  requested by QC
 */
typedef struct MHSI_CC_GET_FILE_TAG
{
    MHSI_INT_FILE_TYPE file_type;                   /*!< File Type */
    MHSI_INT_GET_FILE_INFO_BASE_ON request_type;    /*!< Request type for file retrieval */
    union
    {
        uint32_t date_and_time;                     /*!< If File to be retrieved based on
                                                     *   date and time - specify the date and time
                                                     */
        uint32_t key;                               /*!< If File to be retrieved based on
                                                     *   key - specify the key value
                                                     */
        uint32_t file_index;                        /*!< If File to be retrieved based on
                                                     *   file index - specify the index
                                                     */
    }file_details;
    MHSI_INT_FILE_TYPE_LANG lang_type;
}MHSI_CC_GET_FILE;

 /*!
 *  \brief –  Details for the file requested
 */
typedef struct MHSI_CC_FILE_INFO_TAG
{
    uint32_t start_date_time;                               /*!< Epoch Start date and time  */
    uint32_t end_date_time;                                 /*!< Epoch End date and time */
    uint32_t key_start;                                     /*!< Key Start Value */
    uint32_t key_end;                                       /*!< Key End Value */
    uint32_t file_index;                                    /*!< File Index Value generated In CC*/
    int32_t char_set;                                       /*!< Character set of the file */
    char *decompressed_filename;  /*!< Decompressed file name */
    bool file_always_kept_decompressed;                     /*!< File strategy of the file requested */
    MHSI_API_STORAGE_FILE_SYSTEM storage_file_system;               /*!< Storage section */
    uint32_t file_size;                                     /*!< File size */
} MHSI_CC_FILE_INFO;

 /*!
 *  \brief –  Details for the updated file which needs to be notified to QC
 */
typedef struct MHSI_CC_UPDATED_FILE_INFO_TAG
{
    MHSI_INT_FILE_TYPE mhsi_file_type;          /*!< Updated File type */
    uint32_t file_start_date_and_time;          /*!< Updated File start date and time */
    uint32_t file_end_date_and_time;            /*!< Updated File end date and time */
    uint32_t key_start;                         /*!< Updated File Key start value */
    uint32_t key_end;                           /*!< Updated File Key end value  */
    MHSI_CC_FILE_STATUS file_status;            /*!< Updated File Status */
    bool file_always_kept_decompressed;         /*!< Updated File Strategy */
}MHSI_CC_UPDATED_FILE_INFO;

 /*!
 *  \brief –  Callback function registered by QC to get the
 *            file collection notification.
 *  Parameter description:
 *              mhsi_file_type - MHSI file type
 *              start_day - start day
 *              end_day -  end day
 *              start_time - start time
 *              end_time -  end time
 */
typedef void (*MHSI_CC_FILE_UPDATION_CALLBACK)(
                                        MHSI_CC_UPDATED_FILE_INFO file_info);


/*! @} */


/*****************************************************************************/
/*                     MHSI GENERIC INTERFACES                        */
/*****************************************************************************/

/******************************************************************************
 *  Function Name : MHSI_CC_IFToQC_RegisterCallbackForFileUpdation

 *****************************************************************************/
 /*!
 *  \brief      QC will call this CC function to register a callback
 *              function to get the collection notification.
 *
 *  \param      file_update_callbk_func_ptr - callback function
 *
 *  \return     Returns the status of the request as MHSI_INT_STATUS.
 *              possible values are
 *              MHSI_INT_STATUS_OK - Request executed successfully.
 *              MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre        MHSI was initialized and ready.
 *
 *  \post       QC Callback will be registered with CC
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_IFToQC_RegisterCallbackForFileUpdation(
                 MHSI_CC_FILE_UPDATION_CALLBACK file_update_callbk_func_ptr);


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
                                  MHSI_CC_FILE_INFO*      file_information);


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
MHSI_INT_STATUS MHSI_CC_IFToQC_DeleteFile(const char* file_name);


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
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_IFToQC_CopyFileToBuffer(MHSI_API_STORAGE_FILE_SYSTEM storage_file_system,
                                                const char                   *file_name ,
                                                uint32_t                     file_size,
                                                uint8_t                      *dynamic_schema_ptr);

/******************************************************************************
 *  Function Name : MHSI_CC_IFToQC_IsBinXMLSchemaDynamic
 *****************************************************************************/
 /*!
 *  \brief       Given the binXMLschema type, the function tells if the schema
 *               is dynamic or not based on the config parameter settings which
 *               is known to CC alone.
 *
 *  \param[in]   file_type - type of binXML schema file
 *
 *  \param[out]  dynamic - true if dynamic, false otherwise
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_IFToQC_IsBinXMLSchemaDynamic(MHSI_INT_FILE_TYPE file_type, bool *dynamic);

/******************************************************************************
 *  Function Name : MHSI_CC_IFToQC_ReleaseFile
 *****************************************************************************/
 /*!
 *  \brief          QC will call this CC function to inform CC about the
                    files released, so that CC can delete the same
 *
 *  \param          file_name - File to be released
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre            Files are acquired by CC
 *
 *  \post           CC will delete the file
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_IFToQC_ReleaseFile(const char* file_name);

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
bool MHSI_CC_IFToQC_IsSegmentReplacementInProgress(void);

/******************************************************************************
*  Function Name : MHSI_CC_IFToQC_GetCurrentPrefLanguage
*****************************************************************************/
/*!
*  \brief          This function gets the current preferred language details
*
*  \param[out]      preferred_lang - language details
*
*
*****************************************************************************/
void MHSI_CC_IFToQC_GetCurrentPrefLanguage(char* current_preferred_lang);

/******************************************************************************
*  Function Name : MHSI_CC_IFToQC_GetPrefLanguage
*****************************************************************************/
/*!
*  \brief          This function gets the current preferred language details
*
*  \param[out]      preferred_lang - language details
*
*
*****************************************************************************/
void MHSI_CC_IFToQC_GetPrefLanguage(char* current_preferred_lang);

/******************************************************************************
*  Function Name : MHSI_CC_IFToQC_GetPreferredLanguages
*****************************************************************************/
/*!
*  \brief          This function gets the list of preferred languages
*
*  \param[out]      preferred_lang - language details
*
*****************************************************************************/
void MHSI_CC_IFToQC_GetPreferredLanguages(char* preferred_langs);

/*! @} */

#endif
