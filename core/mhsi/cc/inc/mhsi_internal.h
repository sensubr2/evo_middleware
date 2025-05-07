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
*  Task/Module Name  :CC
*  File Name         :mhsi_internal.h
*  Author            :Pooja S
*  Originated        :19/04/10
*
*  Description       :Internal header file for CC. It exposes
*                     all the deta structures and functions of MHSI module.
*
******************************************************************************/
#ifndef __INC_MHSI_INTERNAL__
#define __INC_MHSI_INTERNAL__

/*! \file mhsi_internal.h
 *  \brief  Internal header file for MH SI component. It provides all the
 *          exposed data structures and interfaces from MHSI.
 */

/******************************************************************************
##############################################################
#                                 Defines of MHSI.                             #
##############################################################
******************************************************************************/

/*!
 *  \brief  Requested operations was successful.
 *          Except this value, all the other return values are warning
 *          or error.
 */
#define MHSI_INT_STATUS_OK                          (0x00000000U)
/*!
 *  \brief  There was an unknown error occurred while executing the request.
 */
#define MHSI_INT_STATUS_NOT_OK                      (0x00000001U)

/*!
 *  \brief  Invalid Parameter
 */
#define MHSI_INT_STATUS_INVALID_PARAMETER           (0x00000002U)

/*!
 *  \brief  Invalid Configuration
 */
#define MHSI_INT_STATUS_INVALID_CONFIG              (0x00000003U)

/*!
 *  \brief  Async - Action will be taken asynchronously
 */
#define MHSI_INT_STATUS_ASYNC                       (0x00000004U)

/*!
 *  \brief  Memory Not Available
 */
#define MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE         (0x00000005U)

/*!
 *  \brief  Files not found
 */
#define MHSI_INT_STATUS_FAILED_FILES_NOT_FOUND      (0x00000006U)

/*!
 *  \brief  Status notifying current list is being updated with updated list
 */
#define MHSI_INT_STATUS_UPDATE_UPDATION_LIST_TO_CURRENT_LIST    (0x00000007U)

/*!
 *  \brief  File acquisition stopped
 */
#define MHSI_INT_STATUS_FILE_ACQUISITION_STOPPED    (0x00000008U)

/*!
 *  \brief  Unable to stop file acquisition
 */
#define MHSI_INT_STATUS_CURRENT_FILE_LIST_ACQUISITION_NOT_STOPPED   (0x00000009U)


/*!
 *  \brief  Information is not available.
 */
#define MHSI_INT_STATUS_INFO_NOT_FOUND                              (0x0000000AU)

/*!
 *  \brief  File Monitoring Failure.
 */
#define MHSI_INT_STATUS_FILE_MONITOR_FAILED                         (0x0000000BU)

/*!
 *  \brief  Disabling File Monitoring Failure.
 */
#define MHSI_INT_STATUS_FILE_DISABLE_MONITOR_FAILED                 (0x0000000CU)

/*!
 *  \brief The requested segment files are not collected
 */
#define MHSI_INT_STATUS_FILE_NOT_COLLECTED                          (0x0000000DU)

/*!
 *  \brief The requested file has failed (timed out)
 */
#define MHSI_INT_STATUS_FILE_FAILED                                 (0x0000000EU)

/*!
 *  \brief The previous segments to the requested file are not collected
 */
#define MHSI_INT_STATUS_FILE_PREVIOUS_NOT_COLLECTED                 (0x0000000FU)

/*!
 *  \brief The requested file is not found in the list
 */
#define MHSI_INT_STATUS_FILE_NOT_FOUND                              (0x00000010U)

/*!
 *  \brief Memory can be gained by releasing the files locked by QC
 */
#define MHSI_INT_STATUS_STOP_QC_ACCESS_FOR_MEM_GAIN                 (0x00000011U)

/*!
 * \brief Busy is returned while changing slot state if the slot is either in
 *        creation or release. So, that the client has to wait to get teh file
 *        until it comes to proper state. This should nto be done in teh case if
 *        the replacement is not in progress(means teh file might be for delete
 *        not for replacement. So, we will never get that file... then there is
 *        no need of waiting on the file)
 */
#define MHSI_INT_STATUS_BUSY                                        (0x00000012U)

/*!
 * \brief This status should be returned from Depth decider if memory is not
 *         available for atleast a segment
 */
#define MHSI_INT_STATUS_BASIC_MEMORY_UNAVAILABLE                    (0x00000013U)

/*!
 *  @brief  Operation was successful but all expected results are not
 *          provided.
 */
#define MHSI_INT_STATUS_PARTIAL                                 (0x00000014U)

/*!
 *  @brief  Feature not supported.
 */
#define MHSI_INT_STATUS_FEATURE_NOT_SUPPORTED                   (0x00000015U)

#define MHSI_INT_STATUS_PARTITION_UNAVAILABLE_NONE_SCHEDULED    (0x00000016U)

/*!
 *  \brief  Maximum number of search results to be stored by QC
 *          This define reserves the memory as 100 * 4, where 4 is teh size of
 *          each search result.
 */
#define MHSI_MAX_SEARCH_RESULTS_STORED_BY_QC        (100U)

/* Invalid Number which will be assigned for the files kept always decompressed */
#define MHSI_INT_INVALID_NUMBER                       (0xFFFFFFFFU)

/* Sets a status field */
#define MHSI_SET_STATUS(status, field)              ((status) |= (field))

/* Reset a status field */
#define MHSI_RESET_STATUS(status, field)            ((status) &= ~(uint32_t)(field))

/* Assign the status */
#define MHSI_ASSIGN_STATUS(status, field)            ((status) = (field))

/*Check status set or not */
#define MHSI_IS_STATUS_SET(status, field)              ((status) & (field))


#define MHSI_COMPONENT_NAME           "MHSI"
#define MHSI_COMPONENT_NAME_CC        "MHSI_CC"
#define MHSI_COMPONENT_NAME_QC        "MHSI_QC"

#define MHSI_ASSERT(assert_val)       assert(assert_val)
/*!
 *  \brief  Source Type
 */
typedef uint32_t MHSI_INT_FILE_SOURCE_TYPE;

/*!\brief  Source type - Start for user validation.*/
#define MHSI_INT_FILE_SOURCE_TYPE_START (0x00U)

/*!\brief  Source type - MHC.*/
#define MHSI_INT_FILE_SOURCE_TYPE_MHC   (0x01U)

/*!\brief  Source type - End for user validation.*/
#define MHSI_INT_FILE_SOURCE_TYPE_END   (0xFFU)

/*! @} */

/*!
 *  \brief  This enumerates the various file types supported by MHSI
 */
typedef uint32_t MHSI_INT_FILE_TYPE;

#define MHSI_INT_FILE_TYPE_START                (0x00000000U)

#define MHSI_INT_FILE_TYPE_SERVICE              (0x00000001U)

#define MHSI_INT_FILE_TYPE_EVENT                (0x00000002U)

#define MHSI_INT_FILE_TYPE_STRING               (0x00000004U)

#define MHSI_INT_FILE_TYPE_GROUP                        (0x00000008U)

#define MHSI_INT_FILE_TYPE_CONTENT_EXTENSION            (0x00000010U)

#define MHSI_INT_FILE_TYPE_STRING_EXTENSION             (0x00000020U)

#define MHSI_INT_FILE_TYPE_STATIC                       (0x00000040U)

#define MHSI_INT_FILE_TYPE_STRINGS_STATIC               (0x00000080U)

#define MHSI_INT_FILE_TYPE_EVENT_BINXML                 (0x00000100U)

#define MHSI_INT_FILE_TYPE_GROUP_BINXML                 (0x00000200U)

#define MHSI_INT_FILE_TYPE_CONTENT_EXTENSION_BINXML     (0x00000400U)

#define MHSI_INT_FILE_TYPE_STATIC_BINXML                (0x00000800U)

#define MHSI_INT_FILE_TYPE_CONTENT_BINXML               (0x00001000U)

#define MHSI_INT_FILE_TYPE_SERVICE_BINXML               (0x00002000U)

#define MHSI_INT_FILE_TYPE_SERVICE_GROUP_BINXML         (0x00004000U)

#define MHSI_INT_FILE_TYPE_RICH_META_DATA               (0x00008000U)

#define MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING        (0x00010000U)

#define MHSI_INT_FILE_TYPE_INVALID                      (0x00020000U)

#define MHSI_INT_FILE_TYPE_ALL                          (0xFFFFFFFEU)

#define MHSI_INT_FILE_TYPE_END                          (0xFFFFFFFFU)

#define MHSI_INT_MAX_CHARS_IN_UINT32                    (11U)


/* Check whether given string handle lies within the segment (given the segment's start and end key)
   The second condition is to consider bucket wraparound.
   In HE (CIG) the string handle consists of 13 bit bucket handle and 19 bits for string handle
   within that bucket. 
   In case if buckets are running out of numbers, the database will contain string handles in
   two discrete ranges one with an upper bound of 0xFFFFFFFF and one with a lower bound of 0.
   To incorporate this the second condition is introduced */
#define IS_STRING_HDL_WITHIN_SEGMENT_FOR_BUCKET_WRAP(key, seg_key_start, seg_key_end) \
                                    ( ((seg_key_start) > (seg_key_end)) &&                  \
                                        (((key) >= (seg_key_start)) || ((key) <= (seg_key_end)) ) \
                                    )

/* Check whether given key is within segment's boundry.
   There is additional check for string DBs (as explained for IS_STRING_HDL_WITHIN_SEGMENT) */
#define IS_KEY_WITHIN_SEGMENT_BOUNDARY(key, seg_key_start, seg_key_end, file_type) \
                                      ( ( ((seg_key_start) <= (seg_key_end)) &&                  \
                                          (((key) >= (seg_key_start)) && ((key) <= (seg_key_end))) \
                                        )                                                       \
                                        ||                                                       \
                                        ( (MHSI_INT_FILE_TYPE_STRING == (file_type)) &&          \
                                          IS_STRING_HDL_WITHIN_SEGMENT_FOR_BUCKET_WRAP((key), (seg_key_start), (seg_key_end)) \
                                        ) \
                                      )

/*!
 * Maximum value for storing the Preferred language
 */
#define MHSI_MAX_LANG_BYTES                     (100U)

/*! @} */

/*!
 * Name of Directory db
 */
#define MHSI_DIRECTORY_FILE_NAME    "directory.db"
/*! @} */

/*!
 * Temporary prefix during decompressing db files
 */
#define TEMP_DECOMPRESSION_PREFIX "dcmp_"

/******************************************************************************
##############################################################
#                                  MHSI Typedefs.                              #
##############################################################
******************************************************************************/
/*! \ingroup mhsi_internal_typedefs
 * @{
 */

/*!
 *  \brief  This enumerates the various decompression techniques to be used
 */
typedef enum MHSI_INT_DECOMPRESSION_MANAGER_TYPE_TAG
{
    MHSI_INT_DECOMPRESSION_MANAGER_TYPE_START = (0x00000000),

    MHSI_INT_DECOMPRESSION_MANAGER_TYPE_NONE  = (0x00000001),
    MHSI_INT_DECOMPRESSION_MANAGER_TYPE_ZLIB  = (0x00000002),

    MHSI_INT_DECOMPRESSION_MANAGER_TYPE_XZ    = (0x00000003),

    MHSI_INT_DECOMPRESSION_MANAGER_TYPE_END   = (0xFFFFFFFF)
} MHSI_INT_DECOMPRESSION_MANAGER_TYPE;

/*!
 *  \brief  This enumerates the various file types used to fetch the languages strings
 */
typedef enum MHSI_INT_FILE_TYPE_LANG_TAG
{
    MHSI_INT_FILE_TYPE_LANG_START       = (0x00000000),
    MHSI_INT_FILE_TYPE_LANG_DEFAULT     = (0x00000001),
    MHSI_INT_FILE_TYPE_LANG_PREF        = (0x00000002),
    MHSI_INT_FILE_TYPE_LANG_END         = (0xFFFFFFFF)
} MHSI_INT_FILE_TYPE_LANG;

/*!
 *  \brief  The file storage type is specified by this enumeration. The
 *          enumeration only indicated the capability of MH SI to support
 *          storage type only if middleware and hardware (platform) support is
 *          available.
 */
typedef enum MHSI_INT_FILE_STORAGE_TYPE_TAG
{
    MHSI_INT_FILE_STORAGE_TYPE_START    = 0x00,   /*!<
                                                   * 0.  It's only to validate
                                                   * the user input.
                                                   */
    MHSI_INT_FILE_STORAGE_TYPE_HDD      = 0x01,    /*!<
                                                    * 1. Module stored
                                                    * in Hard Disk
                                                    */
    MHSI_INT_FILE_STORAGE_TYPE_BFS      = 0x02,    /*!<
                                                    * 2. Module stored in BFS
                                                    */
    MHSI_INT_FILE_STORAGE_TYPE_POSIX    = 0x03,

    MHSI_INT_FILE_STORAGE_TYPE_END      = 0xFF     /*!<
                                                    * 3.  It's only to
                                                    * validate the user input.
                                                    */
} MHSI_INT_FILE_STORAGE_TYPE;

/*!
 *  \brief  This enumerates the internal file status for schedule update notifications
 */
typedef enum MHSI_INT_FILE_LIST_STATUS_TAG
{
    MHSI_INT_FILE_LIST_STATUS_START                     = (0x00000000),  /*!<
                                                           * 0. It's only to validate
                                                           *    the user input.
                                                           */
    MHSI_INT_FILE_LIST_STATUS_COMPLETED                 = (0x00000001),  /*!<
                                                           * 1. File collection
                                                           *    completed
                                                           */
    MHSI_INT_FILE_LIST_STATUS_FAILED                    = (0x00000002),  /*!<
                                                           * 2. This is to
                                                           *    notify client that
                                                           *    failed files will
                                                           *    now be tried for
                                                           *    re-acquisition
                                                           */
    MHSI_INT_FILE_LIST_STATUS_BASIC_MEMORY_UNAVAILABLE  = (0x00000003), /*!<
                                                           * 3. This is to
                                                           *    notify client that
                                                           *    memory is not available
                                                           *    in RAM path atleast
                                                           *    for a segment
                                                           */
    MHSI_INT_FILE_LIST_STATUS_EXTENDED_INFO_AVAILABLE   = (0x00000004), /*!<
                                                           * 3. This is to
                                                           *    notify client that
                                                           *    Extended info is
                                                           *    now available.
                                                           */

    MHSI_INT_FILE_LIST_STATUS_END                       = (0xFFFFFFFF)   /*!<
                                                           * 0xFF. It's only to validate
                                                           *    the user input.
                                                           */
} MHSI_INT_FILE_LIST_STATUS;

/*!
 *  \brief  This enumerates the various file usages supported by MHSI
 */
typedef enum MHSI_SPEC_FILE_USAGE_TAG
{
    MHSI_SPEC_FILE_USAGE_START                      = (0x00000000U),

    MHSI_SPEC_FILE_USAGE_SERVICE                    = (0x00000001U),

    MHSI_SPEC_FILE_USAGE_EVENT                      = (0x00000002U),

    MHSI_SPEC_FILE_USAGE_STRING                     = (0x00000003U),

    MHSI_SPEC_FILE_USAGE_GROUP                      = (0x00000004U),

    MHSI_SPEC_FILE_USAGE_CONTENT_EXTENSION          = (0x00000005U),

    MHSI_SPEC_FILE_USAGE_STRING_EXTENSION           = (0x00000006U),

    MHSI_SPEC_FILE_USAGE_STATIC                     = (0x00000007U),

    MHSI_SPEC_FILE_USAGE_STRINGS_STATIC             = (0x00000008U),

    MHSI_SPEC_FILE_USAGE_EVENT_BINXML               = (0x00000009U),

    MHSI_SPEC_FILE_USAGE_GROUP_BINXML               = (0x0000000AU),

    MHSI_SPEC_FILE_USAGE_CONTENT_EXTENSION_BINXML   = (0x0000000BU),

    MHSI_SPEC_FILE_USAGE_STATIC_BINXML              = (0x0000000CU),

    MHSI_SPEC_FILE_USAGE_CONTENT_BINXML             = (0x0000000DU),

    MHSI_SPEC_FILE_USAGE_SERVICE_BINXML             = (0x0000000EU),

    MHSI_SPEC_FILE_USAGE_SERVICE_GROUP_BINXML       = (0x0000000FU),

    MHSI_SPEC_FILE_USAGE_RICH_META_DATA             = (0x00000010U),

    MHSI_SPEC_FILE_USAGE_RICH_META_DATA_STRING      = (0x00000011U),

    MHSI_SPEC_FILE_USAGE_INVALID                    = (0x00000012U),

    MHSI_SPEC_FILE_USAGE_END                        = (0xFFFFFFFFU)
}MHSI_SPEC_FILE_USAGE;

/*!
 *  \brief  Return status of the Internal functions of MHSI
 */

typedef uint32_t MHSI_INT_STATUS;

void MHSI_LockSegmentReplacementMutex(void);

void MHSI_UnLockSegmentReplacementMutex(void);

void MHSI_QC_HandleCloseDB(char* old_file_name );

#endif /* __INC_INT_MHSI__ */

