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
*  Project Name      :MHC SDLM Client
*  Task/Module Name  :MHC SDLm Internal header
*  File Name         :sdlm_internal.h
*  Author            :SHIV K
*  Originated        :25/08/2016
*
*  Description       :Internal header file for MHC SDLM Client. It exposes
*                     all the deta structures and functions of SDLM module.
*
******************************************************************************/
#ifdef __cplusplus

    extern "C" {

#endif

#ifndef __INC_SDLM_INTERNAL__
#define __INC_SDLM_INTERNAL__

#include "apisdlm.h"


/*! \file sdlm_internal.h
 *  \brief  Internal header file for SDLM component. It provides all the
 *          exposed data structures and interfaces from SDLM.
 */

/******************************************************************************
##############################################################
#                                 Defines of SDLM.                             #
##############################################################
******************************************************************************/
/*!
 *  \brief  Return status of the Internal functions of SDLM
 */

typedef uint32_t SDLM_INT_STATUS;


/*!
 *  \brief  Requested operations was successful.
 *          Except this value, all the other return values are warning
 *          or error.
 */
#define SDLM_INT_STATUS_OK                          (0x00000000U)
/*!
 *  \brief  There was an unknown error occurred while executing the request.
 */
#define SDLM_INT_STATUS_NOT_OK                      (0x00000001U)

/*!
 *  \brief  Invalid Parameter
 */
#define SDLM_INT_STATUS_INVALID_PARAMETER           (0x00000002U)

/*!
 *  \brief  Invalid Configuration
 */
#define SDLM_INT_STATUS_INVALID_CONFIG              (0x00000003U)

/*!
 *  \brief  Async - Action will be taken asynchronously
 */
#define SDLM_INT_STATUS_ASYNC                       (0x00000004U)

/*!
 *  \brief  Memory Not Available
 */
#define SDLM_INT_STATUS_MEMORY_NOT_AVAILABLE         (0x00000005U)

/*!
 *  \brief  Files not found
 */
#define SDLM_INT_STATUS_FAILED_FILES_NOT_FOUND      (0x00000006U)

/*!
 *  \brief  Status notifying current list is being updated with updated list
 */
#define SDLM_INT_STATUS_UPDATE_UPDATION_LIST_TO_CURRENT_LIST    (0x00000007U)

/*!
 *  \brief  File acquisition stopped
 */
#define SDLM_INT_STATUS_FILE_ACQUISITION_STOPPED    (0x00000008U)

/*!
 *  \brief  Unable to stop file acquisition
 */
#define SDLM_INT_STATUS_CURRENT_FILE_LIST_ACQUISITION_NOT_STOPPED   (0x00000009U)


/*!
 *  \brief  Information is not available.
 */
#define SDLM_INT_STATUS_INFO_NOT_FOUND                              (0x0000000AU)

/*!
 *  \brief  File Monitoring Failure.
 */
#define SDLM_INT_STATUS_FILE_MONITOR_FAILED                         (0x0000000BU)

/*!
 *  \brief  Disabling File Monitoring Failure.
 */
#define SDLM_INT_STATUS_FILE_DISABLE_MONITOR_FAILED                 (0x0000000CU)

/*!
 *  \brief The requested segment files are not collected
 */
#define SDLM_INT_STATUS_FILE_NOT_COLLECTED                          (0x0000000DU)

/*!
 *  \brief The requested file has failed (timed out)
 */
#define SDLM_INT_STATUS_FILE_FAILED                                 (0x0000000EU)

/*!
 *  \brief The previous segments to the requested file are not collected
 */
#define SDLM_INT_STATUS_FILE_PREVIOUS_NOT_COLLECTED                 (0x0000000FU)

/*!
 *  \brief The requested file is not found in the list
 */
#define SDLM_INT_STATUS_FILE_NOT_FOUND                              (0x00000010U)


/*!
 * \brief Busy is returned while changing slot state if the slot is either in
 *        creation or release. So, that the client has to wait to get teh file
 *        until it comes to proper state. This should nto be done in teh case if
 *        the replacement is not in progress(means teh file might be for delete
 *        not for replacement. So, we will never get that file... then there is
 *        no need of waiting on the file)
 */
#define SDLM_INT_STATUS_BUSY                                        (0x00000012U)

/*!
 * \brief This status should be returned from Depth decider if memory is not
 *         available for atleast a segment
 */
#define SDLM_INT_STATUS_BASIC_MEMORY_UNAVAILABLE                    (0x00000013U)

/*!
 *  @brief  Operation was successful but all expected results are not
 *          provided.
 */
#define SDLM_INT_STATUS_PARTIAL                                 (0x00000014U)

/*!
 *  @brief  Feature not supported.
 */
#define SDLM_INT_STATUS_FEATURE_NOT_SUPPORTED                   (0x00000015U)

#define SDLM_INT_STATUS_PARTITION_UNAVAILABLE_NONE_SCHEDULED    (0x00000016U)

/*!
 *  SDLM max payload size
 */
#define SDLM_MAX_PAYLOAD_SIZE       (255U)


/*!
 *  \brief  Max length of the filename including NUL terminator
 */
#define SDLM_MAX_FILE_NAME_LENGTH                   (128U)


/* Sets a status field */
#define SDLM_SET_STATUS(status, field)              ((status) |= (field))

/* Reset a status field */
#define SDLM_RESET_STATUS(status, field)            ((status) &= ~(uint32_t)(field))

/* Assign the status */
#define SDLM_ASSIGN_STATUS(status, field)            ((status) = (field))

/*Check status set or not */
#define SDLM_IS_STATUS_SET(status, field)              ((status) & (field))

/* Maximum number of clients that can be registered for vsCVT Notification */
#define SDLM_INT_MAX_CLIENTS                           (2U)

/* Handle value 0 and 0xFFFF are reserved */
#define SDLM_UNIQUE_HANDLE_COUNT_MIN_VALUE     (0x01)
#define SDLM_UNIQUE_HANDLE_COUNT_MAX_VALUE     (0x0FFE)

#define SDLM_GET_NEXT_UNIQUE_HANDLE(current_handle) \
            if ((current_handle) == SDLM_UNIQUE_HANDLE_COUNT_MAX_VALUE) \
            { \
                (current_handle) = SDLM_UNIQUE_HANDLE_COUNT_MIN_VALUE; \
            } \
            else \
            { \
                (current_handle) += 1; \
            }

#define SDLM_CLIENT_CREATE_HANDLE(array_index, unique_number) \
                        ( 0x00C00000 | (((unique_number) & 0xFFF) << 16) | (array_index))

#define SDLM_CLIENT_GET_ARRAY_INDEX(client_handle) \
                        ((client_handle) & 0xFF)

#define SDLM_COMPONENT_NAME           "SDLM"
#define SDLM_COMPONENT_NAME_CC        "SDLM_CC"
#define SDLM_COMPONENT_NAME_QC        "SDLM_QC"

#define SDLM_ASSERT(assert_val)       assert(assert_val)
/*!
 *  \brief  Source Type
 */
typedef uint32_t SDLM_INT_FILE_SOURCE_TYPE;

/*!\brief  Source type - Start for user validation.*/
#define SDLM_INT_FILE_SOURCE_TYPE_START (0x00U)

/*!\brief  Source type - MHC.*/
#define SDLM_INT_FILE_SOURCE_TYPE_MHC   (0x01U)

/*!\brief  Source type - End for user validation.*/
#define SDLM_INT_FILE_SOURCE_TYPE_END   (0xFFU)

/*! @} */

/*!
 *  \brief  This enumerates the various file types supported by MHC SDLM Client
 */
typedef uint32_t SDLM_INT_FILE_TYPE;

#define SDLM_INT_FILE_TYPE_START                (0x00000000U)

#define SDLM_INT_FILE_TYPE_PAIT              (0x00000001U)

#define SDLM_INT_FILE_TYPE_vsCVT                (0x00000002U)

#define SDLM_INT_FILE_TYPE_CRX               (0x00000004U)

#define SDLM_INT_FILE_TYPE_ZIP                        (0x00000008U)

#define SDLM_INT_FILE_TYPE_INVALID                      (0x00008000U)

#define SDLM_INT_FILE_TYPE_ALL                          (0xFFFFFFFEU)

#define SDLM_INT_FILE_TYPE_END                          (0xFFFFFFFFU)


/*****************************************************************************
*                               Enumaration Area                             *
*****************************************************************************/

/*
 * Enumeration is to hold the various states of a client.
 * Each clinet has its own state.
 */
typedef enum _SDLM_CLIENT_STATE_
{
    SDLM_CLIENT_STATE_INVALID = 0 ,   /* 0. Invalid state of client */
    SDLM_CLIENT_STATE_IDLE = 1,      /* 1. Client is not enabled, it free slot
                                      that can be used */
    SDLM_CLIENT_STATE_CREATED = 2,   /* 2. Client is created and all the required
                                      resources are allocated. Ready to use or
                                      running state of a Clinet. */
    SDLM_CLIENT_STATE_DELETE_REQUEST_IN_PROGRESS = 3
                                    /* 3. Client enters this state due to explicit
                                      Client destroy request from client.
                                      Client is deleted, shall not be used any
                                      time. Here SDLM is trying to free all the
                                      resources held by a client.  */
} SDLM_CLIENT_STATE;


/******************************************************************************
##############################################################
#                                  SDLM Typedefs.                              #
##############################################################
******************************************************************************/
/*! \ingroup sdlm_internal_typedefs
 * @{
 */


/*!
 *  \brief  The file storage type is specified by this enumeration. The
 *          enumeration only indicated the capability of SDLM to support
 *          storage type only if middleware and hardware (platform) support is
 *          available.
 */
typedef enum SDLM_INT_FILE_STORAGE_TYPE_TAG
{
    SDLM_INT_FILE_STORAGE_TYPE_START    = 0x00,   /*!<
                                                   * 0.  It's only to validate
                                                   * the user input.
                                                   */
    SDLM_INT_FILE_STORAGE_TYPE_HDD      = 0x01,    /*!<
                                                    * 1. Module stored
                                                    * in Hard Disk
                                                    */
    SDLM_INT_FILE_STORAGE_TYPE_BFS      = 0x02,    /*!<
                                                    * 2. Module stored in BFS
                                                    */
    SDLM_INT_FILE_STORAGE_TYPE_POSIX    = 0x03,

    SDLM_INT_FILE_STORAGE_TYPE_END      = 0xFF     /*!<
                                                    * 3.  It's only to
                                                    * validate the user input.
                                                    */
} SDLM_INT_FILE_STORAGE_TYPE;

/*!
 *  \brief  This enumerates the internal file status for schedule update notifications
 */
typedef enum SDLM_INT_FILE_LIST_STATUS_TAG
{
    SDLM_INT_FILE_LIST_STATUS_START                     = (0x00000000),  /*!<
                                                           * 0. It's only to validate
                                                           *    the user input.
                                                           */
    SDLM_INT_FILE_LIST_STATUS_COMPLETED                 = (0x00000001),  /*!<
                                                           * 1. File collection
                                                           *    completed
                                                           */
    SDLM_INT_FILE_LIST_STATUS_FAILED                    = (0x00000002),  /*!<
                                                           * 2. This is to
                                                           *    notify client that
                                                           *    failed files will
                                                           *    now be tried for
                                                           *    re-acquisition
                                                           */
    SDLM_INT_FILE_LIST_STATUS_BASIC_MEMORY_UNAVAILABLE  = (0x00000003), /*!<
                                                           * 3. This is to
                                                           *    notify client that
                                                           *    memory is not available
                                                           *    in RAM path atleast
                                                           *    for a segment
                                                           */
    SDLM_INT_FILE_LIST_STATUS_EXTENDED_INFO_AVAILABLE   = (0x00000004), /*!<
                                                           * 3. This is to
                                                           *    notify client that
                                                           *    Extended info is
                                                           *    now available.
                                                           */

    SDLM_INT_FILE_LIST_STATUS_END                       = (0xFFFFFFFF)   /*!<
                                                           * 0xFF. It's only to validate
                                                           *    the user input.
                                                           */
} SDLM_INT_FILE_LIST_STATUS;

/*!
 *  \brief  This enumerates the various file usages supported by SDLM
 */
typedef enum SDLM_SPEC_FILE_USAGE_TAG
{
    SDLM_SPEC_FILE_USAGE_START                      = (0x00000000U),

    SDLM_SPEC_FILE_USAGE_PAIT                    = (0x00000001U),

    SDLM_SPEC_FILE_USAGE_vxCVT                      = (0x00000002U),

    SDLM_SPEC_FILE_USAGE_CRX                     = (0x00000003U),

    SDLM_SPEC_FILE_USAGE_ZIP                      = (0x00000004U),

    SDLM_SPEC_FILE_USAGE_INVALID                    = (0x00000010U),

    SDLM_SPEC_FILE_USAGE_END                        = (0xFFFFFFFFU)
}SDLM_SPEC_FILE_USAGE;

/* SDLM Internal client structure to hold all the details of the client */
typedef struct _SDLM_INT_CLIENT_INFO_
{
    SDLM_API_CLIENT_INFO            info;    /* client info received via API */
    SDLM_API_HANDLE                 handle;  /* unique number given to caller as client handle */
    SDLM_CLIENT_STATE               state;   /* client state */
    UBYTE                           version; /* Version of the Application which is notified */
} SDLM_INT_CLIENT_INFO;

/********************************************************************************
 *  Function Name :SDLM_ValidateClientHandle
 ********************************************************************************/
 /*!
 * @brief        This function validates the client handle
 *
 * @param[in]....client_handle
 *
 * @return       TRUE if valid client_handle
 *               FALSE if invalid cleint_handle
 *
 *******************************************************************************/

BOOLEAN SDLM_ValidateClientHandle ( SDLM_API_HANDLE client_handle );


#endif /* __INC_INT_SDLM__ */

#ifdef __cplusplus

}

#endif /* __cplusplus */


