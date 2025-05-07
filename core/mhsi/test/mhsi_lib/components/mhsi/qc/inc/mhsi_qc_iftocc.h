/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name                : MHSI
*  Task/Module Name            : Query Controller
*  File Name                   : mhsi_qc_iftocc.h
*  Author                      : Srinivasa Gopala P K
*  Originated                  : 03/05/2010
*
*  Description                 : This header file contains interfaces provided
*                                to Content Controller.
*
******************************************************************************/
#ifndef __INC_INT_QC_IFtoCC
#define __INC_INT_QC_IFtoCC

/*! \file mhsi_qc_iftocc.h
 *  \brief  Interface header file for MH.SI. It lists all the
 *          data structures and interfaces provided by QC for CC.
 */

/******************************************************************************
##############################################################
#                                 Defines of MHSI.                             #
##############################################################
******************************************************************************/
/*! \ingroup mhsi_internal_defines
 * @{
 */

/*!
 *  \brief –  Release All Files.
 */
#define MHSI_QC_IFTOCC_RELEASE_ALL_FILES (0xFFFFFFFFU)

/*! @} */

/******************************************************************************
##############################################################
#                               Enumerations Section.                         #
##############################################################
******************************************************************************/
/*! \ingroup mhsi_internal_enums
 * @{
 */

typedef enum MHSI_QC_DIR_REQUEST_TYPE_TAG
{
    MHSI_QC_DIR_REQUEST_TYPE_GET_UNIQUE_LANG_LIST, /* get list of unique lang's */
    MHSI_QC_DIR_REQUEST_TYPE_GET_RECORDS_FOR_LANG /* get all rows of a lang */
}MHSI_QC_DIR_REQUEST_TYPE;

/*! @} */

/******************************************************************************
#############################################################
#                              Typedefs & Data Structures.                            #
#############################################################
******************************************************************************/
/*! \ingroup mhsi_qc_iftocc typedefs and structures
  * @{
  */

/*!
 *  \brief –  Directory DB info structure
 */
typedef struct MHSI_QC_DIRECTORY_DB_INFO_TAG
{
    char filename[MHSI_MAX_FILE_NAME_LENGTH];
    uint32_t version;
    uint32_t size;
    uint32_t compressed_size;
    uint32_t start_date_time;
    uint32_t end_date_time;
    uint32_t model_id;
    uint32_t usage;
    uint32_t key_start;
    uint32_t key_end;
    int32_t schema_version;
    char lang[4];
    int32_t char_set;
}MHSI_QC_DIRECTORY_DB_INFO;

/*!
 *  \brief –  callback function to get the directory db contents one at a time
 *  Parameter description:
 *              directory_db_info - directory db per record info

 */
typedef void (*MHSI_QC_DIR_DBINFO_CALLBACK) (
                                MHSI_QC_DIRECTORY_DB_INFO *directory_db_info);

/*!
 *  \brief –  structure holding file names
 */
typedef struct MHSI_QC_RELEASE_FILE_INFO_TAG
{
    char file_name[MHSI_MAX_FILE_NAME_LENGTH];
    MHSI_INT_FILE_TYPE file_type; /**< this is required to find
                                    *  corresponding list */
}MHSI_QC_RELEASE_FILE_INFO;

/*!
 * \brief   - output containing list of unique languages.
 */
typedef struct MHSI_QC_DIR_LANG_INFO_TAG
{
    char *lang_list;
    uint8_t num_of_languages;
}MHSI_QC_DIR_LANG_INFO;

/*!
 *  \brief –  structure for requesting on Directory db.
 */
typedef struct MHSI_QC_IFTOCC_DIR_CRITERIA_TAG
{
    MHSI_QC_DIR_REQUEST_TYPE request_type;
    MHSI_QC_DIR_DBINFO_CALLBACK directory_db_callback;
    char *directory_db_name;
    union
    {
        char *language;
            /*!< Input, lang string to be provided by caller */
        MHSI_QC_DIR_LANG_INFO *lang_list;
            /*!< Output, Memory should be provided by caller */
    }element;
}MHSI_QC_IFTOCC_DIR_CRITERIA;

/*! @} */

/******************************************************************************
##############################################################
#                               Function prototypes.                          #
##############################################################
******************************************************************************/
/*! \ingroup mhsi_internal_functions
 * @{
 */

/*******************************************************************************
 *  Function Name : MHSI_QC_IFToCC_ReleaseFiles
 ******************************************************************************/
 /*!
 *  @brief          This function is used to release the requested file from
 *                  Content Controller. If the requested file cannot be released
 *                  a ASYNC status shall be returned.
 *
 *  @param[in]      number_of_files - Number of files to be released.
 *  @param[in]      file_list - Set of structures, which contain the name
 *                              and the type of the file to be realeased.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_IFToCC_ReleaseFiles(
                                        uint32_t number_of_files,
                                        const MHSI_QC_RELEASE_FILE_INFO *file_list);

/*******************************************************************************
 *  Function Name : MHSI_QC_HandleRunLevel
 ******************************************************************************/
 /*!
 *  @brief          This function is used to handle all run levels
 *
 *  @param[in]      run_level - Run Level
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_HandleRunLevel(MHSI_API_RUN_LEVEL run_level);


/*******************************************************************************
 *  Function Name : MHSI_QC_IFToCC_GetLanguages
 ******************************************************************************/
 /*!
 *  @brief          This function is used to get the languages that are
 *                  listed in directory database.
 *
 *  @param[in/out]  request_criteria - criteria to fetch languages from
 *                  directory database.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_IFToCC_GetLanguages(
                            const MHSI_QC_IFTOCC_DIR_CRITERIA *request_criteria);

/*******************************************************************************
 *  Function Name : MHSI_QC_IFToCC_GetDirRecords
 ******************************************************************************/
 /*!
 *  @brief          This function is used to fetch the records from directory
 *                  database as per the requested criteria.
 *
 *  @param[in/out]  request_criteria - criteria to fetch records from
 *                  directory database.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 ******************************************************************************/
MHSI_INT_STATUS MHSI_QC_IFToCC_GetDirRecords(
                            const MHSI_QC_IFTOCC_DIR_CRITERIA *request_criteria);
/*! @} */

#endif /* __INC_QC_IFtoCC__ */

