/*
    Copyright (c) NDS Limited 2009

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef MSM_MFS_H_
#define MSM_MFS_H_

/* ICD Rule - comp_common.h file always includes comp_common.h */
#include "msm_common.h"
#include "msm_mfs_common.h"
#include "systemtime.h"
#include "systemlocator.h"
#include "nds/xstd.h"
#include "msm_types.h"
#include "system_common.h"
#include "pdm_fs.h"


/** @cond PUBLIC_API */

/******************************************************************************/
/**
 *   @addtogroup MSM_MFS
 *   @{
******************************************************************************/


/*    The MSM_MFS_H module defines the objects:
    1. shrec object (SHared RECoring) - defines the recording to a physical media file, Metadata files, and
    the vfiles related to this recording
    2. vfiles (virtual files) - defines the virtual files on top of the MSM physical media file and the Metadata files.


    The main power of using the vfile abstraction is that it allows multiple business entities to overlap each
    other in their use of the media stream, while at the same time being totally independent.
*/

/** @brief mfs generic handle
*/

typedef uint32_t        MSM_MFS_HANDLE;

/** @brief mfs handle invalid value
*/
#define MSM_MFS_HANDLE_ILLEGAL (0xFFFFFFFF)

/** @brief shrec handle
*/
typedef MSM_MFS_HANDLE      MSM_MFS_SHREC_HANDLE;

/** @brief shrec handle invalid value
*/
#define MSM_MFS_SHREC_HANDLE_ILLEGAL (MSM_MFS_HANDLE_ILLEGAL)

/** @brief Vfile handle
*/
typedef MSM_MFS_HANDLE      MSM_MFS_VFILE_HANDLE;

/** @brief vfile handle illegal value
*/
#define MSM_MFS_VFILE_HANDLE_ILLEGAL (MSM_MFS_HANDLE_ILLEGAL)

/** @brief Maximum app private data size */
#define MSM_MFS_PRIVATE_DATA_SIZE    (16)   /**< Client private data size is 16 */

/** @brief application private data
*/
typedef struct MSM_MFS_PRIVATE_DATA_TAG
{
    uint8_t private_data[MSM_MFS_PRIVATE_DATA_SIZE]; /*!< The application private data. */
} MSM_MFS_PRIVATE_DATA;


/** @brief vfile list handle
*/
typedef MSM_MFS_HANDLE      MSM_MFS_VFLIST_HANDLE;

/** @brief vfile list handle illegal value
*/
#define MSM_MFS_VFLIST_HANDLE_ILLEGAL (MSM_MFS_HANDLE_ILLEGAL)


/* ICD RULE - Return status per component interface */

#define MSM_MFS_STATUS_OK                        (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_NONE, MSM_MFS_STAT_VAL_OK))                          /*!< @brief Success  */
#define MSM_MFS_STATUS_ERROR                     (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_ERROR))                     /*!< @brief General failure  */
#define MSM_MFS_STATUS_INVALID_SHREC_HANDLE      (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_INVALID_SHREC_HANDLE))      /*!< @brief Invalid shrec handle */
#define MSM_MFS_STATUS_MAX_SHREC_REACHED         (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_MAX_SHREC_REACHED))         /*!< @brief Maximum number of shrecs in the system has been reached */
#define MSM_MFS_STATUS_MAX_SHREC_HANDLES_REACHED (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_MAX_SHREC_HANDLES_REACHED)) /*!< @brief Maximum number of shrec handles has been reached */
#define MSM_MFS_STATUS_SHREC_NOT_OPEN_FOR_RECORD (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_SHREC_NOT_OPEN_FOR_RECORD)) /*!< @brief Shrec not open for record */
#define MSM_MFS_STATUS_INVALID_VFILE_HANDLE      (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_INVALID_VFILE_HANDLE))      /*!< @brief Invalid vfile handle */
#define MSM_MFS_STATUS_MAX_VFILE_REACHED         (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_MAX_VFILE_REACHED))         /*!< @brief Maximum number of vfiles for shrec has been reached. */
#define MSM_MFS_STATUS_MAX_VFILE_HANDLES_REACHED (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_MAX_VFILE_HANDLES_REACHED)) /*!< @brief Maximum number of vfile open handles for vfile */
#define MSM_MFS_STATUS_VFILE_NOT_CLOSED          (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_VFILE_NOT_CLOSED))          /*!< @brief Vfile not closed when deleted */
#define MSM_MFS_STATUS_INVALID_RELATIVE          (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_INVALID_RELATIVE))          /*!< @brief Unknown relative parameter */
#define MSM_MFS_STATUS_OUT_OF_VFILE_BOUND        (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_OUT_OF_VFILE_BOUND))        /*!< @brief Vfile manipulation out of bounds */
#define MSM_MFS_STATUS_INVALID_LOCATOR           (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_INVALID_LOCATOR))           /*!< @brief Invalid SYSTEMLOCATOR_Handle */
#define MSM_MFS_STATUS_CAN_NOT_CREATE_SHREC      (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_CAN_NOT_CREATE_SHREC))      /*!< @brief Shrec can not create because of file system error */
#define MSM_MFS_STATUS_OUT_OF_SHREC_BOUND        (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_OUT_OF_SHREC_BOUND))        /*!< @brief Shrec manipulation out of bounds */
#define MSM_MFS_STATUS_ALREADY_OPEN_IN_WRITE     (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_ALREADY_OPEN_IN_WRITE))     /*!< @brief Already open with write permissions by another client. */
#define MSM_MFS_STATUS_RECORD_NOT_STARTED        (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_RECORD_NOT_STARTED))        /*!< @brief The record still didn't really start (MDI didn't start yet) . */
#define MSM_MFS_STATUS_VFILE_RECORD_SESSION_NOT_ACTIVE      (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_VFILE_RECORD_SESSION_NOT_ACTIVE))   /*!< @brief The vfile record session didn't start yet */
#define MSM_MFS_STATUS_NO_PERMISSIONS            (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_NO_PERMISSIONS))            /*!< @brief The client doesn't have the permissions for an action. */
#define MSM_MFS_STATUS_INVALID_PERMISSION_TYPE   (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_INVALID_PERMISSION_TYPE))   /*!< @brief The client gives an invalid permission value */
#define MSM_MFS_STATUS_GENERAL_FILE_SYSTEM_ERROR (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_GENERAL_FILE_SYSTEM_ERROR)) /*!< @brief General FS error */
#define MSM_MFS_STATUS_NOT_SUPPORTED             (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_NOT_SUPPORTED))             /*!< @brief Function not supported */
#define MSM_MFS_STATUS_NOT_IMPLEMENTED           (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_NOT_IMPLEMENTED))           /*!< @brief Function not implemented */
#define MSM_MFS_STATUS_TRUNCATION_ABORT          (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_TRUNCATION_ABORT))          /*!< @brief the truncation operation is aborted.  */
#define MSM_MFS_STATUS_GC_HOLE_REACHED           (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_GC_HOLE_REACHED))           /*!< @brief GC hole was reached.  */
#define MSM_MFS_STATUS_MAX_SESSION_REACHED       (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_MAX_SESSION_REACHED))       /*!< @brief Too many sessions are opened.  */
#define MSM_MFS_STATUS_INVALID_SESSION_HANDLE    (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_INVALID_SESSION_HANDLE))    /*!< @brief Session handle is invalid.  */
#define MSM_MFS_STATUS_INVALID_CLIENT_ID         (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_INVALID_CLIENT_ID))         /*!< @brief Client ID is invalid.  */
#define MSM_MFS_STATUS_INVALID_NAME              (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_INVALID_NAME))              /*!< @brief Name is invalid.  */
#define MSM_MFS_STATUS_ALREADY_OPEN              (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_ALREADY_OPEN))              /*!< @brief Entity is already opened.  */
#define MSM_MFS_STATUS_OBJECT_NOT_FOUND          (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_OBJECT_NOT_FOUND))          /*!< @brief Object not found. */
#define MSM_MFS_STATUS_NOT_READY                 (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_NOT_READY))                 /*!< @brief MFS is not yet ready for operations */
#define MSM_MFS_STATUS_INVALID_VFLIST_HANDLE     (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_INVALID_VFLIST_HANDLE))     /*!< @brief Invalid vfile list handle */
#define MSM_MFS_STATUS_INSUFFICIENT_STORAGE      (SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_MFS_IF_ID, SEVERITY_SEVERE, MSM_MFS_STAT_VAL_INSUFFICIENT_STORAGE))      /*!< @brief Insufficient storage */


/* @brief bitmask of vfile creation options */
#define MSM_MFS_VCREATE_OPT_NONE              0x0U
#define MSM_MFS_VCREATE_OPT_KEEP_REC          0x1U /*!< means that the new vfile should continue to track the recording. */
#define MSM_MFS_VCREATE_OPT_TEMP              0x2U /*!< Whether the new vfile is a temporary vfile (i.e. not persistent). */
#define MSM_MFS_VCREATE_OPT_QUERY             0x4U /*!< The vfile is created for queries only (the handling is the same as a temp vfile). */

#define MFS_MSM_MAX_PATH_BUFFER_SIZE          100  /*!< Minimum size of a directory path name INCLUDING NULL character. */

/** @brief MSM_MFS_SIZE_OPERATIONS, for get size function  */
typedef enum MSM_MFS_SIZE_OPERATIONS_
{
    E_MSM_MFS_SIZE_OPERATIONS_UNDEF=0,
    E_MSM_MFS_SIZE_OPERATIONS_TOTAL, /*!< The total size of the vfile */
    E_MSM_MFS_SIZE_OPERATIONS_SHARED,/*!< The shared content size of the vfile */
    E_MSM_MFS_SIZE_OPERATIONS_ALL, /*!< For both TOTAL and SHARED */
    E_MSM_MFS_SIZE_OPERATIONS_LAST /*!< dummy - last enum value */
}MSM_MFS_SIZE_OPERATIONS;

/** @brief MSM_MFS_LIST_SIZE_OPERATIONS for get list size function  */
typedef enum MSM_MFS_LIST_SIZE_OPERATIONS_
{
    E_MSM_MFS_LIST_SIZE_OPERATIONS_UNDEF=0,
    E_MSM_MFS_LIST_SIZE_OPERATIONS_SUM,/*!< Simple sum of vfiles */
    E_MSM_MFS_LIST_SIZE_OPERATIONS_UNION,/*!< Count shared content only once */
    E_MSM_MFS_LIST_SIZE_OPERATIONS_LAST /*!< dummy - last enum value */
}MSM_MFS_LIST_SIZE_OPERATIONS;

/** @brief MSM_MFS_FILE_PERMISSION permission used on shrecs and vfiles opening  */
typedef enum MSM_MFS_FILE_PERMISSION_
{
    E_MSM_MFS_FILE_PERMISSION_UNDEF=0, /*!< Undefined value for the permissions */
    E_MSM_MFS_FILE_PERMISSION_WRITE, /*!< Write permission (it gives also read permission). */
    E_MSM_MFS_FILE_PERMISSION_READ, /*!< It gives read permission only. */
    E_MSM_MFS_FILE_PERMISSION_LAST /*!< dummy - last enum value */
}MSM_MFS_FILE_PERMISSION;


/** @brief MSM_MFS_REQUEST_MODE defines all the possible modes to perform a specific operation  */
typedef enum MSM_MFS_REQUEST_MODE_
{
    E_MSM_MFS_REQUEST_MODE_UNDEF=0, /*!< Undefined value for the request mode */
    E_MSM_MFS_REQUEST_MODE_EXACT, /*!< perform the operation exactly how it was requested */
    E_MSM_MFS_REQUEST_MODE_BEST_EFFORT, /*!< perform the operation by doing the best effort relative to the request */
    E_MSM_MFS_REQUEST_MODE_LAST /*!< dummy - last enum value */
}MSM_MFS_REQUEST_MODE;

/** @brief MSM_MFS_SHREC_STATE defines all the possible states
          of a shrec */
typedef enum MSM_MFS_SHREC_STATE_
{
    E_MSM_MFS_SHREC_STATE_NOT_EXIST, /*!<  The vfile doesn't exist */
    E_MSM_MFS_SHREC_STATE_NOT_AFFECTED, /*!<  The vfile was not affected by a truncation or a reboot process*/
    E_MSM_MFS_SHREC_STATE_PARTIALLY_TRUNCATED, /*!< The truncation caused the trim of the vfile to end */
    E_MSM_MFS_SHREC_STATE_CORRUPTED, /*!<  The vfile was identified as corrupted (it may happen during the reboot process for example),
                                           or the truncation caused the vfile to be fully truncated: vend < vstart.
                                      */
    E_MSM_MFS_SHREC_STATE_LAST /*!< dummy - last enum value */
}MSM_MFS_SHREC_STATE;

/** @brief MSM_MFS_VFILE_STATE defines all the possible states
          of a vfile */
typedef enum MSM_MFS_VFILE_STATE_
{
    E_MSM_MFS_VFILE_STATE_NOT_EXIST, /*!<  The vfile doesn't exist */
    E_MSM_MFS_VFILE_STATE_NOT_AFFECTED, /*!<  The vfile was not affected by a truncation or a reboot process*/
    E_MSM_MFS_VFILE_STATE_PARTIALLY_TRUNCATED, /*!< the truncation caused the trim of the vfile to end */
    E_MSM_MFS_VFILE_STATE_CORRUPTED, /*!<  The vfile was identified as corrupted (it may happen during the reboot process for example)*/
    E_MSM_MFS_VFILE_STATE_LAST /*!< dummy - last enum value */
}MSM_MFS_VFILE_STATE;

/** @brief bit mask for MSM_MFS_REQUEST_STATUS */
#define MSM_MFS_REQUEST_STATUS_INVALID  (0U)
#define MSM_MFS_REQUEST_STATUS_BOF      (1U)
#define MSM_MFS_REQUEST_STATUS_EOF      (2U)
typedef uint32_t MSM_MFS_REQUEST_STATUS;

/** @brief Shrec information
*/
typedef struct MSM_MFS_SHREC_INFO_
{
    MSM_MFS_SHREC_STATE          shrec_state; /*!<  the state of the shrec */
    xint64_t                     shrec_end_position; /*!< the end position of the shrec (in msecs).
                                                     If the state is E_MSM_MFS_SHREC_STATE_PARTIALLY_TRUNCATED
                                                     this is the last truncation position, if the state is
                                                     E_MSM_MFS_SHREC_STATE_NOT_AFFECTED this is the current end shrec.
                                                     For the other states, this field is not relevant. */
} MSM_MFS_SHREC_INFO;


/** @brief Vfile information
*/
typedef struct MSM_MFS_VFILE_INFO_
{
    MSM_MFS_VFILE_STATE          vfile_state; /*!<  the state of the vfile*/
    xint64_t                     vfile_start_time; /*!< the start time of the vfile (absolute time in msecs )*/
    xint64_t                     vfile_duration; /*!< the duration of the vfile in msecs*/
    xint64_t                     vfile_size_bytes; /*!< the length of the vfile in bytes*/
} MSM_MFS_VFILE_INFO;


/** @brief Garbage collection callback
*/
typedef struct MSM_MFS_DELETE_SHREC_INFO_TAG_
{
    SYSTEMLOCATOR_Handle    shrec_locator; /*!< The shrec locator that has been deleted. */
    MSM_MFS_PRIVATE_DATA   *pPrivate_data; /*!< The private data that was passed by the call MSM_MFS_Shrec_Create. */
} MSM_MFS_DELETE_SHREC_INFO;

/**  @brief Delete shrec listener function. {ASYNC}
  *
  *  The last vfile of a shrec which is deleted causes the deletion of the shrec
  *  and so causes this callback (if the shrec was still open when the last vfile
  *  was deleted, the shrec will be deleted when close shrec will be called).
  *
  *  @param[in] pDeleteShrec_info Information regarding the deleted shrec.
  *
  *  @note pDeleteShrec_info shall only be valid for the life of this listener function.
  *        The listener function should not block.
  *  @note the client should only copy the essential information and process it in its own context.
  */
typedef void (* MSM_MFS_DELETE_SHREC_LISTENER)  (const MSM_MFS_DELETE_SHREC_INFO *pDeleteShrec_info);


/** @brief Creating hole in Shrec
*/
typedef struct _MSM_MFS_GC_HOLE_POSITION
{
    xint64_t startTime;
    xint64_t endTime;
    xint64_t startBytes;
    xint64_t endBytes;
} MSM_MFS_GC_HOLE_POSITION;


/** @addtogroup MSM_MFS_CONSTRUCTORS
  * The following APIs are used for initializing and terminating the MFS.

  *  @{
  */
/**   @brief Client Init of MFS.

@retval #MSM_MFS_STATUS_OK on success
@retval other error status when another error occurs.

*/
SYSTEM_STATUS MSM_MFS_Init(void);


/**   @brief Client Term of MFS.

@retval #MSM_MFS_STATUS_OK on success
@retval other error status when another error occurs.

*/
SYSTEM_STATUS MSM_MFS_Term(void);


/** @}
  * End of group belonging
  */

/** @addtogroup MSM_MFS_Shrec
  * The following APIs are operations performed on a shrec - Create a shrec, create a vfile, start and stop shrec recording session,
  * append a shrec and other operations.
  *  @{
  */



/**   @brief Creates and initializes a new shrec in the system.

    The returned shrec handle is unique in the system.

     @param[in] pPrivate_data client's private data for this shrec. It is a pointer to an #MSM_MFS_PRIVATE_DATA structure
        or a null pointer.
     @param[in] pPartition the partition where to create the shrec {SIZENULL SIZECONST(255)}
     @param[out] pShrec_handle A unique handle for the shrec.

     @retval #MSM_MFS_STATUS_OK on success
     @retval #MSM_MFS_STATUS_MAX_SHREC_HANDLES_REACHED when the maximum number of shrec handles has been reached.
     @retval other error status when another error occurs.

     @see #MSM_MFS_Shrec_CreateVfile(), #MSM_MFS_Shrec_Close()
*/
SYSTEM_STATUS MSM_MFS_Shrec_Create(const MSM_MFS_PRIVATE_DATA *pPrivate_data,
                                   const uint8_t              *pPartition,
                                   MSM_MFS_SHREC_HANDLE       *pShrec_handle);

/**   @brief Creates and initializes a new shrec in the system.

    The returned shrec handle is unique in the system.

     @param[in] diskHandle - the disk handle.
     @param[in] pPrivate_data client's private data for this shrec. It is a pointer to an #MSM_MFS_PRIVATE_DATA structure
        or a null pointer.
     @param[in] pPartition the partition where to create the shrec {SIZENULL SIZECONST(255)}
     @param[out] pShrec_handle A unique handle for the shrec.

     @retval #MSM_MFS_STATUS_OK on success
     @retval #MSM_MFS_STATUS_MAX_SHREC_HANDLES_REACHED when the maximum number of shrec handles has been reached.
     @retval other error status when another error occurs.

     @see #MSM_MFS_Shrec_CreateVfile(), #MSM_MFS_Shrec_Close()
*/
SYSTEM_STATUS MSM_MFS_Shrec_Create_By_Disk(SYSTEMCOMMON_DEVICE_HANDLE  diskHandle,
                                           const MSM_MFS_PRIVATE_DATA *pPrivate_data,
                                           const uint8_t              *pPartition,
                                           MSM_MFS_SHREC_HANDLE       *pShrec_handle);

/**   @brief Open an existing shrec for appending.

      @param[in] shrec_locator The shrec locator
      @param[out] pShrec_handle A unique handle for the shrec.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_LOCATOR when the shrec name does not exist in the system.
      @retcal #MSM_MFS_STATUS_NO_PERMISSIONS when there is no permission to append the shrec (e.g legacy shrec)
      @retval other error status when another error occurs.

      @pre A shrec already exists and is closed.

      @see #MSM_MFS_Shrec_Create(), #MSM_MFS_Vfile_Append(), #MSM_MFS_Shrec_Close().

      @note When the recording resumes there is a "hole" in the content. This is a pure append operation - there is no guarantee that the
      "stitch" is done in a way that will not cause a glitch at playback time.
*/

SYSTEM_STATUS MSM_MFS_Shrec_Append (SYSTEMLOCATOR_Handle        shrec_locator,
                                           MSM_MFS_SHREC_HANDLE     *pShrec_handle);


/**   @brief Opens a shrec for read only operations.

      @param[in] shrec_locator The locator of the shrec
      @param[out] pShrec_handle A unique handle in the MSM_MFS system to the Shrec

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_LOCATOR when the shrec referred to by the locator does not exist in the system.
      @retval #MSM_MFS_STATUS_MAX_SHREC_HANDLES_REACHED when the maximum number of shrec handles has been reached.
      @retval other error status when another error occurs.

      @pre A shrec exists in the system.
*/
SYSTEM_STATUS   MSM_MFS_Shrec_Open (SYSTEMLOCATOR_Handle        shrec_locator,
                                    MSM_MFS_SHREC_HANDLE       *pShrec_handle);

/**   @brief Closes the shrec.

      Closes the shrec. The shrec handle will be invalid after the shrec is closed, and cannot be
      used in other functions.

      @param[in] shrec_handle The shrec handle

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_SHREC_HANDLE when the shrec handle parameter does not refer to an open shrec.
      @retval other error status when another error occurs.

      @post shrec handle is not valid.
*/
SYSTEM_STATUS MSM_MFS_Shrec_Close (MSM_MFS_SHREC_HANDLE shrec_handle);



/**   @brief Creates a new vfile associated with a shrec handle.

      Vfile origin, start and end points are not set.

      @param[in] shrec_handle The shrec handle
      @param[in] options -  a bitmask of options (see MSM_MFS_VCREATE_OPT_*):
                            currently only  #MSM_MFS_VCREATE_OPT_TEMP and #MSM_MFS_VCREATE_OPT_QUERY
                            are supported in this function.
      @param[in] pPrivate_data Client private data. It is a pointer to an #MSM_MFS_PRIVATE_DATA structure
        or a null pointer.
      @param[out] pVFile_handle A unique handle in the MSM_MFS system to the created vfile

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_SHREC_HANDLE when the shrec handle parameter is an invalid handle
      @retval #MSM_MFS_STATUS_MAX_VFILE_REACHED when the maximum number of vfiles per shrec is reached
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_Shrec_CreateVfile (MSM_MFS_SHREC_HANDLE   shrec_handle,
                                         uint32_t               options,
                                     const MSM_MFS_PRIVATE_DATA *pPrivate_data,
                                     MSM_MFS_VFILE_HANDLE   *pVFile_handle);


/**   @brief Creates a new vfile that contains a specific segment of the shrec.

      Vfile start equals start_segment_offset, Vfile end equals end_segment_offset, Vfile origin is set to start_segment_offset.

      @param[in] shrec_handle The shrec handle
      @param[in] start_segment_offset The offset for the beginning of the segment.
      @param[in] end_segment_offset The offset for the end of the segment.
      @param[in] options -  a bitmask of options (see MSM_MFS_VCREATE_OPT_*):
                            #MSM_MFS_VCREATE_OPT_KEEP_REC, means that the new vfile continue to track the recording.
                            #MSM_MFS_VCREATE_OPT_TEMP, means that the new vfile is not persistent.
                            #MSM_MFS_VCREATE_OPT_QUERY, means that the vfile is for query only.
      @param[in] mode - E_MSM_MFS_REQUEST_MODE_EXACT means that the operation should be done exactly how it was requested,
                        if the status MSM_MFS_STATUS_GC_HOLE_REACHED is returned, it means that the request failed.
                        E_MSM_MFS_REQUEST_MODE_BEST_EFFORT means that the best effort should be done in order to perform the request.
                        if the status MSM_MFS_STATUS_GC_HOLE_REACHED is returned, it means that the request didn't completely
                        succeeded but MFS made its best effort.
      @param[in] pPrivate_data Client private data. It is a pointer to an #MSM_MFS_PRIVATE_DATA structure
        or a null pointer.
      @param[out] pVFile_handle A unique handle in the MSM_MFS system to the created vfile

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_SHREC_HANDLE when the shrec handle parameter is an invalid handle
      @retval #MSM_MFS_STATUS_MAX_VFILE_REACHED when the maximum number of vfiles per shrec is reached
      @retval #MSM_MFS_STATUS_RECORD_NOT_STARTED when the record didn't really start
      @retval #MSM_MFS_STATUS_GC_HOLE_REACHED if there is a hole between the requested start and the requested end.
      @retcal #MSM_MFS_STATUS_NO_PERMISSIONS when there is no permission to clone a segment of the shrec (e.g legacy shrec).
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_Shrec_CloneSegment (MSM_MFS_SHREC_HANDLE           shrec_handle,
                                          MSM_VFILE_POSITION             start_segment_offset,
                                          MSM_VFILE_POSITION             end_segment_offset,
                                          uint32_t                       options,
                                          MSM_MFS_REQUEST_MODE           mode,
                                          const MSM_MFS_PRIVATE_DATA    *pPrivate_data,
                                          MSM_MFS_VFILE_HANDLE          *pVFile_handle);



/**   @brief Converts UTC time to the file position recorded at that time within the shrec.

      If at the exact time, there is no content in the shrec for that time, the function will return the closest point to that
      time within the shrec.

      @param[in] shrec_handle The shrec handle
      @param[in] time_to_convert The UTC time to be converted.
      @param[out] pShrec_time_offset The offset within the shrec.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_SHREC_HANDLE when the shrec handle parameter is an invalid handle
      @retval #MSM_MFS_STATUS_RECORD_NOT_STARTED when the record didn't really start
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_Shrec_ConvertTimeToOffset (MSM_MFS_SHREC_HANDLE   shrec_handle,
                                     SYSTEMTIME_TIMEDATE                        time_to_convert,
                                                 xint64_t              *pShrec_time_offset);

/**   @brief Retrieves recording UTC time of a file position within the shrec.

      If at the exact time there is no content in the shrec for that time, the function will return the closest point to that
      time within the shrec.

      @param[in] shrec_handle The shrec handle
      @param[in] shrec_offset_to_convert The shrec offset to be converted
      @param[out] pTime The UTC recording time of the position.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_SHREC_HANDLE when the shrec handle parameter is an invalid handle
      @retval #MSM_MFS_STATUS_RECORD_NOT_STARTED when the record didn't really start
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_Shrec_ConvertOffsetToTime (MSM_MFS_SHREC_HANDLE   shrec_handle,
                                                 xint64_t               shrec_offset_to_convert,
                                     SYSTEMTIME_TIMEDATE        *pTime);

/**   @brief Creates a locator identifying the shrec.

      The locator may be used for identifying the shrec after it is closed, for persistent storage,
      and for creating a connection.

      @param[in] shrec_handle The shrec handle
      @param[out] pShrec_locator The locator that contains identification of the shrec.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_SHREC_HANDLE when the shrec handle parameter is an invalid handle
      @retval #MSM_MFS_STATUS_NO_PERMISSIONS if the shrec_handle is not a handle with write permissions
      @retval other error status when another error occurs.

      @pre The shrec is opened.
*/
SYSTEM_STATUS MSM_MFS_Shrec_CreateLocator (MSM_MFS_SHREC_HANDLE shrec_handle,
                                     SYSTEMLOCATOR_Handle               *pShrec_locator);

/**   @brief Returns the shrec information relevant to the specified shrec.

      @param[in] shrec_locator - the locator of the shrec.

      @param[out] pShrec_info  - struct which contains the shrec info
                                 of the specified shrec

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_LOCATOR when the locator doesn't exist or is invalid
      @retval other error status when another error occurs.
 */
SYSTEM_STATUS MSM_MFS_Shrec_GetInfo (SYSTEMLOCATOR_Handle            shrec_locator,
                                     MSM_MFS_SHREC_INFO             *pShrec_info);

/**   @brief Returns if a shrec exists.

      The functions returns if the shrec, identified by its locator, exists.

      If the client wants to check if the shrec exists, for better performance it should
      only call MSM_MFS_Shrec_GetInfo, because this function
      also returns the state E_MSM_MFS_SHREC_STATE_NOT_EXIST.
      Nevertheless, the API allows making two separate calls if it is more convenient for the MFS client, but
      the API should take the performance impact into account.


      @param[in] shrec_locator - The locator of the shrec.
      @param[out] pIsExist -  Boolean which return the answer: XTRUE means that the shrec exists, XFALSE if the shrec does not exist.

      @retval #MSM_MFS_STATUS_OK on success
      @retval other error status when another error occurs.

*/
SYSTEM_STATUS MSM_MFS_Shrec_IsExist(SYSTEMLOCATOR_Handle        shrec_locator,
                                    bool                    *pIsExist);


/**   @brief Truncates shrec to prepare it for append

      @param[in] shrec_locator - Locator of shrec to be truncated
      @param[out] is_truncated - indicates whether the actual truncation was performed
      @param[out] truncate_pos - the truncation point in absolute shrec time in milliseconds

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_ERROR in case of other error.
      @retval other error status when another error occurs.
 */
SYSTEM_STATUS MSM_MFS_Shrec_Truncate(SYSTEMLOCATOR_Handle shrec_locator, bool * is_truncated, xint64_t * truncate_pos);


/**   @brief Create holes in shrec

      Note. Only PDL's are supported and they must have the status IMPORT_SUCCESS
      @param[in] shrec_locator - Locator of shrec to have holes made in it.
      @param[in] gcHolePositions - a point to a list of goles to create.
      @param[in] numHolePositions - the number of items in list.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_ERROR in case of other error.
      @retval other error status when another error occurs.
 */
SYSTEM_STATUS MSM_MFS_CreateHolesInShrec (SYSTEMLOCATOR_Handle shrec_locator, const MSM_MFS_GC_HOLE_POSITION *gcHolePositions, uint32_t numHolePositions);


/** @}
  * End of group belonging
  */

/** @addtogroup MSM_MFS_SHREC_CALLBACKS
  * The following APIs are for register to callback relative to shrec information.
  *  @{
  */

/**   @brief Register deleted shrec listener.

      @param[in] DeleteShrecListener The listener function.

      @retval #MSM_MFS_STATUS_OK on success
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_Shrec_RegisterDeleteListener (MSM_MFS_DELETE_SHREC_LISTENER   DeleteShrecListener);


/**   @brief Unregister deleted shrec listener.

      @param[in] DeleteShrecListener The listener callback function

      @retval #MSM_MFS_STATUS_OK on success
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_Shrec_UnregisterDeleteListener (MSM_MFS_DELETE_SHREC_LISTENER DeleteShrecListener);


/**   @brief Set the shrec source locator.

      @param[in] shrec_handle Shrec handle
      @param[in] source_locator Source locator
      @retval #MSM_MFS_STATUS_OK on success
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_Shrec_SetSourceLocator(MSM_MFS_SHREC_HANDLE shrec_handle, SYSTEMLOCATOR_Handle source_locator);


/**   @brief Get the shrec source locator.

      @param[in] shrec_handle Shrec handle
      @param[out] source_locator Source locator (caller responsible to delete locator)
      @retval #MSM_MFS_STATUS_OK on success
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_Shrec_GetSourceLocator(MSM_MFS_SHREC_HANDLE shrec_handle, SYSTEMLOCATOR_Handle *source_locator);


/**   @brief Get disk UID for shrec.

      @param[in] shrec_locator Shrec locator
      @param[out] pDiskUid Disk UID
      @retval #MSM_MFS_STATUS_OK on success
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_Shrec_GetDiskUID(SYSTEMLOCATOR_Handle shrec_locator, PDM_FS_UID *pDiskUid);

                                              
/** @}
  * End of group belonging
  */

/** @addtogroup MSM_MFS_VFILE
  * The following APIs are vfile operations.
  *  @{
  */


/**   @brief Opens an existing vfile for appending the recording.


      @param[in] vfile_locator The locator identifying the vfile.
      @param[out] pVFile_handle The unique handle in the MSM_MFS system to the reopened vfile.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_LOCATOR when the vfile referred to by the locator does not exist in the system.
      @retval #MSM_MFS_STATUS_MAX_VFILE_HANDLES_REACHED
       when the maximum number of vfile handles for the same vfile are in use.
      @retval other error status when another error occurs.

      @pre A vfile has already been created and it is closed for recording.
      @note This function is meant especially for append mode. If the user wants to open
            the vfile with write permissions but not in append mode, it should use
            the function MSM_MFS_Vfile_Open with write permissions.
*/
SYSTEM_STATUS MSM_MFS_Vfile_Append (SYSTEMLOCATOR_Handle                vfile_locator,
                                     MSM_MFS_VFILE_HANDLE   *pVFile_handle);


/**   @brief Opens a vfile for operations.

      @param[in] vfile_locator The locator of the vfile
      @param[in] file_permission In which permission to open the vfile.
                 Only one client can open the vfile with write permissions in parallel.
                 There is no limits with read permissions.
      @param[out] pVFile_handle A unique handle in the MSM_MFS system to the loaded vfile

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_LOCATOR when the vfile referred to by the locator does not exist in the system.
      @retval #MSM_MFS_STATUS_MAX_VFILE_HANDLES_REACHED
when the maximum number of vfile handles for the same vfile are in use.
      @retval #MSM_MFS_STATUS_ALREADY_OPEN_IN_WRITE if it is already opened with write permissions.
      @retval other error status when another error occurs.

      @pre A vfile exists in the system.
      @note If the user wants to open the vfile in append mode, it should use the function MSM_MFS_Vfile_Append.
            For any other usage of the vfile with write permissions, this function is the appropriate one.

*/
SYSTEM_STATUS   MSM_MFS_Vfile_Open (SYSTEMLOCATOR_Handle                vfile_locator,
                                    MSM_MFS_FILE_PERMISSION             file_permission,
                                    MSM_MFS_VFILE_HANDLE    *pVFile_handle);


/**   @brief Closes a vfile when no longer needed.

      @param[in] vfile_handle The handle of the vfile.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_VFILE_HANDLE when the shrec handle parameter is an invalid handle
      @retval other error status when another error occurs.

      @post The vfile_handle may no longer be used.
*/
SYSTEM_STATUS MSM_MFS_Vfile_Close (MSM_MFS_VFILE_HANDLE vfile_handle);

/**   @brief Clones a vfile from an existing vfile by getting the handle of the original vfile.

      Vfile origin, start and end points are the same as those of original_vfile_handle AT THE TIME OF THE CLONING.
      If original_vfile_handle
      is currently recording, then the newly created vfile end point will be set to the recording point at the time of the cloning and
      will NOT continue to record automatically.

      @param[in] original_vfile_handle The original vfile to be cloned.
      @param[in] options -  a bitmask of options (see MSM_MFS_VCREATE_OPT_*):
                            #MSM_MFS_VCREATE_OPT_KEEP_REC, means that the new vfile continue to track the recording.
                            #MSM_MFS_VCREATE_OPT_TEMP, means that the new vfile is not persistent.
                            #MSM_MFS_VCREATE_OPT_QUERY, means that the new vfile is for query only.
      @param[in] pNew_private_data Client private data for the newly created vfile. It is a pointer to an #MSM_MFS_PRIVATE_DATA structure
        or a null pointer.
      @param[out] pNew_vfile_handle A unique handle in the MSM_MFS system to the created vfile

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_VFILE_HANDLE when the vfile handle parameter is an invalid handle
      @retval #MSM_MFS_STATUS_MAX_VFILE_REACHED when the maximum number of vfiles per shrec is reached
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_Vfile_Clone_By_Handle (MSM_MFS_VFILE_HANDLE          original_vfile_handle,
                                             uint32_t                      options,
                                             const MSM_MFS_PRIVATE_DATA   *pNew_private_data,
                                             MSM_MFS_VFILE_HANDLE         *pNew_vfile_handle);

/**   @brief Clones a vfile from an existing vfile by getting the locator of the original vfile.

      Vfile origin, start and end points are the same as those of original_vfile_handle
      AT THE TIME OF THE CLONING.

      If this function is called, it means that the vfile is not open. If the vfile is open,
      the previous function Clone_By_handle should be called.

      @param[in] original_vfile_locator The original vfile to be cloned.
       @param[in] options -  a bitmask of options (see MSM_MFS_VCREATE_OPT_*):
                            #MSM_MFS_VCREATE_OPT_KEEP_REC, means that the new vfile continues to track the recording.
                            #MSM_MFS_VCREATE_OPT_TEMP, means that the new vfile is not persistent.
                            #MSM_MFS_VCREATE_OPT_QUERY, means that the new vfile is for query only.
      @param[in] pNew_private_data Client private data for the newly created vfile. It is a pointer to an #MSM_MFS_PRIVATE_DATA structure
        or a null pointer.
      @param[out] pNew_vfile_handle A unique handle in the MSM_MFS system to the created vfile

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_LOCATOR when the locator param is an invalid locator
      @retval #MSM_MFS_STATUS_MAX_VFILE_REACHED when the maximum number of vfiles per shrec is reached
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_Vfile_Clone_By_Locator (SYSTEMLOCATOR_Handle           original_vfile_locator,
                                              uint32_t                       options,
                                              const MSM_MFS_PRIVATE_DATA    *pNew_private_data,
                                              MSM_MFS_VFILE_HANDLE          *pNew_vfile_handle);

/**   @brief Deletes a vfile.

      Deleting a vfile may not actually release disk space if it overlaps with another vfile (either partially or completely).
      Once a vfile has been deleted, no MSM_MFS call may be made to it.

      @param[in] vfile_locator A locator referring to the vfile to be deleted.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_LOCATOR when the vfile referred to by the locator does not exist in the system.
      @retval #MSM_MFS_STATUS_VFILE_NOT_CLOSED when an open vfile is deleted.
      @retval other error status when another error occurs.

      @pre The vfile is closed.
*/

SYSTEM_STATUS MSM_MFS_Vfile_Delete(SYSTEMLOCATOR_Handle             vfile_locator);


/**   @brief Creates a locator identifying the vfile.

      The locator may be used for identifying the vfile after it is closed, for persistent storage, and for creating a connection.

      @param[in] vfile_handle The vfile handle
      @param[out] pVfile_locator The locator that contains identification of the vfile.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_VFILE_HANDLE when the vfile handle parameter is an invalid handle
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_Vfile_CreateLocator (MSM_MFS_VFILE_HANDLE vfile_handle,
                                     SYSTEMLOCATOR_Handle               *pVfile_locator);


/**   @brief Sets a vfile in a recording state.

      If not set, then the function sets vstart and vorigin to the current position in the recording.
      The vend will now track the live point (i.e. the end of the pfile).

      @param[in] vfile_handle The handle of the vfile that enters recording state.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_VFILE_HANDLE when the vfile handle parameter is an invalid handle
      @retval other error status when another error occurs.

      @pre A vfile has been created.
*/
SYSTEM_STATUS MSM_MFS_Vfile_StartRecordingSession (MSM_MFS_VFILE_HANDLE vfile_handle);

/**   @brief Sets a vfile in a recording state after the recording was stopped.

      The function will not change vstart and vorigin.
      The vend will now track the live point (i.e. the end of the pfile).

      @param[in] vfile_handle The handle of the vfile that enters recording state.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_VFILE_HANDLE when the vfile handle parameter is an invalid handle.
      @retcal #MSM_MFS_STATUS_NO_PERMISSIONS when there is no permission to resume the recording.
                                             (e.g vfile of legacy shrec).
      @retval other error status when another error occurs.

      @pre A vfile has been opened for append.

*/
SYSTEM_STATUS MSM_MFS_Vfile_ResumeRecordingSession (MSM_MFS_VFILE_HANDLE vfile_handle);

/**   @brief Takes a vfile out of recording state.

      Vfile start and origin will remain the same as before the function was called. Vfile end will be set to the current point
      in the recording at the time the function is called.
      Effectively this sets the vend of the vfile to NOW.

      @param[in] vfile_handle The handle of the vfile.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_VFILE_HANDLE when the vfile handle parameter is an invalid handle
      @retval #MSM_MFS_STATUS_NO_PERMISSIONS if the shrec_handle is not a handle with write permissions
      @retval other error status when another error occurs.

      @pre Vfile is in recording state.

      @see #MSM_MFS_Vfile_StartRecordingSession()
*/
SYSTEM_STATUS MSM_MFS_Vfile_StopRecordingSession (MSM_MFS_VFILE_HANDLE vfile_handle);

/**   @brief Check if a vfile is recording.

      The function returns true if the vfile is recording.

      @param[in] vfile_handle The handle of the vfile that enters recording state.
      @param[out] pIsRecording - true if the vfile is recording, false otherwise.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_VFILE_HANDLE when the vfile handle parameter is an invalid handle.

      @retval other error status when another error occurs.

      @pre A vfile has been opened for append.

*/
SYSTEM_STATUS MSM_MFS_Vfile_IsRecording (MSM_MFS_VFILE_HANDLE   vfile_handle,
                                         bool                  *pIsRecording);

/**   @brief Trims the start of the vfile.

      @param[in] vfile_handle The handle of the vfile
      @param[in] requested_offset The requested position of the vstart. This position must be within the current vfile boundaries.
      @param[in] relative_to - The relative position to get the new vstart offset.
      @param[out] pNew_offset The new position of the vstart after the function was executed.
                              The reference point is the ref point passed in the parameter relative_to.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_VFILE_HANDLE when the vfile handle parameter is an invalid handle
      @retval #MSM_MFS_STATUS_INVALID_RELATIVE when the relative parameter has an invalid value
      @retval #MSM_MFS_STATUS_OUT_OF_VFILE_BOUND when the the new vstart is out of vfile bounds
      @retcal #MSM_MFS_STATUS_NO_PERMISSIONS when there is no permission to trim the vfile
                                            (e.g vfile of legacy shrec, handle w/o write permissions)
      @retval other error status when another error occurs.
      @post The vfile vstart is set to  pNew_offset.
*/
SYSTEM_STATUS MSM_MFS_Vfile_TrimStart (MSM_MFS_VFILE_HANDLE vfile_handle,
                                       MSM_VFILE_POSITION       requested_offset,
                                       MSM_REF_POINT        relative_to,
                                       MSM_VFILE_POSITION      *pNew_offset);

/**   @brief Trims the end of the vfile.

      @param[in] vfile_handle The handle of the vfile
      @param[in] requested_offset The requested position of the vend. This position must be within the current vfile boundaries.
      @param[in] relative_to - The relative position to get the new vend offset.
      @param[out] pNew_offset The new position of the vend after the function was executed.
                              The reference point is the ref point passed in the parameter relative_to.

      @retval #MSM_MFS_STATUS_OK on success.
      @retval #MSM_MFS_STATUS_INVALID_VFILE_HANDLE when the vfile handle parameter is an invalid handle.
      @retval #MSM_MFS_STATUS_INVALID_RELATIVE when the relative parameter has an invalid value.
      @retval #MSM_MFS_STATUS_OUT_OF_VFILE_BOUND when the the new vend is out of vfile bounds.
      @retcal #MSM_MFS_STATUS_NO_PERMISSIONS when there is no permission to trim the vfile
                                            (e.g vfile of legacy shrec, handle w/o write permissions)
      @retval other error status when another error occurs.

      @post The vfile vstart is set to  pNew_offset.
*/
SYSTEM_STATUS MSM_MFS_Vfile_TrimEnd (MSM_MFS_VFILE_HANDLE   vfile_handle,
                                     MSM_VFILE_POSITION     requested_offset,
                                     MSM_REF_POINT          relative_to,
                                     MSM_VFILE_POSITION    *pNew_offset);


/**   @brief Extends the start of the vfile.

      @param[in] vfile_handle The handle of the vfile
      @param[in] requested_offset The requested position of the vstart.
                                  This position must be smaller than the beginning of the vfile.
      @param[in] mode - E_MSM_MFS_REQUEST_MODE_EXACT means that the operation should be done for the exact point that was given.
                        If the status MSM_MFS_STATUS_GC_HOLE_REACHED is returned, it means that the request failed.
                        E_MSM_MFS_REQUEST_MODE_BEST_EFFORT means that the best effort should be done in order to perform the request.
                        If the status MSM_MFS_STATUS_GC_HOLE_REACHED is returned, it means that the request didn't completely
                        succeeded but MFS made its best effort.
      @param[in] relative_to - The relative position to get the start offset.
      @param[out] pNew_offset The new position of the vstart after the function was executed.
                              The reference point is the ref point passed in the parameter relative_to.

      @retval #MSM_MFS_STATUS_OK on success.
      @retval #MSM_MFS_STATUS_INVALID_VFILE_HANDLE when the vfile handle parameter is an invalid handle.
      @retval #MSM_MFS_STATUS_INVALID_RELATIVE when the relative parameter has an invalid value.
      @retval #MSM_MFS_STATUS_OUT_OF_VFILE_BOUND when the requested vstart is invalid.
      @retval #MSM_MFS_STATUS_GC_HOLE_REACHED if there is a hole between the requested start and the end.
      @retcal #MSM_MFS_STATUS_NO_PERMISSIONS when there is no permission to extend the vfile
                                            (e.g vfile of legacy shrec, handle w/o write permissions).
      @retval other error status when another error occurs

      @post The vfile vstart is set to  pNew_offset.
*/
SYSTEM_STATUS MSM_MFS_Vfile_ExtendStart (MSM_MFS_VFILE_HANDLE   vfile_handle,
                                         MSM_VFILE_POSITION     requested_offset,
                                         MSM_MFS_REQUEST_MODE    mode,
                                         MSM_REF_POINT          relative_to,
                                         MSM_VFILE_POSITION    *pNew_offset);

/**   @brief Extends the end of the vfile.

      @param[in] vfile_handle The handle of the vfile
      @param[in] requested_offset The requested position of the vend.
                                  This position must be bigger than the end of the vfile.
      @param[in] mode - E_MSM_MFS_REQUEST_MODE_EXACT means that the operation should be done for the exact point that was given
                        If the status MSM_MFS_STATUS_GC_HOLE_REACHED is returned, it means that the request failed.
                        E_MSM_MFS_REQUEST_MODE_BEST_EFFORT means that the best effort should be done in order to perform the request.
                        If the status MSM_MFS_STATUS_GC_HOLE_REACHED is returned, it means that the request didn't completely
                        succeeded but MFS made its best effort.
      @param[in] relative_to - The relative position to get the end offset.
      @param[out] pNew_offset The new position of the vend after the function was executed.
                              The reference point is the ref point passed in the parameter relative_to.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_VFILE_HANDLE when the vfile handle parameter is an invalid handle
      @retval #MSM_MFS_STATUS_INVALID_RELATIVE when the relative parameter has an invalid value
      @retval #MSM_MFS_STATUS_OUT_OF_VFILE_BOUND when the the new vend is out of vfile bounds
      @retval #MSM_MFS_STATUS_GC_HOLE_REACHED if there is a hole between the start and the requested end.
      @retcal #MSM_MFS_STATUS_NO_PERMISSIONS when there is no permission to extend the vfile
                                            (e.g vfile of legacy shrec, handle w/o write permissions).
      @retval other error status when another error occurs

      @post The vfile vstart is set to  pNew_offset.
*/
SYSTEM_STATUS MSM_MFS_Vfile_ExtendEnd (MSM_MFS_VFILE_HANDLE     vfile_handle,
                                       MSM_VFILE_POSITION           requested_offset,
                                       MSM_MFS_REQUEST_MODE     mode,
                                       MSM_REF_POINT            relative_to,
                                       MSM_VFILE_POSITION          *pNew_offset);




/**   @brief Gets the maximum extendable boundaries.

      @param[in] vfile_handle - The handle of the vfile.
      @param[in] relative_to - The relative position to get the maximum extendable boundaries.
      @param[out] pMax_vfile_start - The maximum extendable vstart for the vfile,
                  relative_to field will be set to the value given in the relative_to parameter.
      @param[out] pMax_vfile_end - The maximum extendable vend for the vfile,
                  relative_to field will be set to the value given in the relative_to parameter.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_VFILE_HANDLE when the vfile handle parameter is an invalid handle
      @retval #MSM_MFS_STATUS_INVALID_RELATIVE when the relative parameter has an invalid value
      @retval #MSM_MFS_STATUS_RECORD_NOT_STARTED when the record didn't really start
      @retval other error status when another error occurs.
*/

SYSTEM_STATUS MSM_MFS_Vfile_GetMaxExtendBoundaries (MSM_MFS_VFILE_HANDLE    vfile_handle,
                                                    MSM_REF_POINT           relative_to,
                                                    MSM_VFILE_POSITION     *pMax_vfile_start,
                                                    MSM_VFILE_POSITION     *pMax_vfile_end);


/**   @brief Creates shrec and vfile for import

      @param[in] options - options for the vfile creation
      @param[in] pPrivate_data Client private data. It is a pointer to an #MSM_MFS_PRIVATE_DATA structure
               or a null pointer.
      @param[in] pPartition the partition where to create the shrec {SIZENULL SIZECONST(255)}
      @param[out] pVFile_handle - handle to the created vfile

      @retval #MSM_MFS_STATUS_OK on success
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_CreateImportVFile(uint32_t                    options,
                                        const MSM_MFS_PRIVATE_DATA *pPrivate_data,
                                        const uint8_t              *pPartition,
                                        MSM_MFS_VFILE_HANDLE       *pVFile_handle);


/**   @brief Creates shrec and vfile for import according on a specified disk.

      @param[in] diskHandle - the disk device handle on which to create the shrec and vfile for import.
      @param[in] options - options for the vfile creation
      @param[in] pPrivate_data Client private data. It is a pointer to an #MSM_MFS_PRIVATE_DATA structure
               or a null pointer.
      @param[in] pPartition the partition where to create the shrec {SIZENULL SIZECONST(255)}
      @param[out] pVFile_handle - handle to the created vfile

      @retval #MSM_MFS_STATUS_OK on success
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_CreateImportVFileByDisk (SYSTEMCOMMON_DEVICE_HANDLE  diskHandle,
                                              uint32_t                     options,
                                              const MSM_MFS_PRIVATE_DATA  *pPrivate_data,
                                              const uint8_t               *pPartition,
                                              MSM_MFS_VFILE_HANDLE        *pVFile_handle);


/**   @brief Reports beginning of stream file download process

      @param[in] vfile_handle - handle of import vfile for which download has started.

      @retval #MSM_MFS_STATUS_OK on success
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_ImportProcessStarted(MSM_MFS_VFILE_HANDLE vfile_handle);

/**   @brief Reports completion of download.  This function updates shrec and vfile
             boundaries according to the size of downloaded stream file

      @param[in] vfile_handle - handle of import vfile for which the download has completed

      @retval #MSM_MFS_STATUS_OK on success
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_ImportProcessEnded(MSM_MFS_VFILE_HANDLE vfile_handle);

/**   @brief Returns expected duration of import vfile. The function can succeed only
             if import of metadata is completed

      @param[in] vfile_handle - handle of import vfile
      @param[out] pExpected_duration - expected duration of vfile in milliseconds

      @retval #MSM_MFS_STATUS_OK on success
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_ImportGetExpectedDuration(MSM_MFS_VFILE_HANDLE vfile_handle,
                                                xint64_t            *pExpected_duration);


/**   @brief Creates BDL shrec and vfile for import

      @param[in] options - options for the vfile creation
      @param[in] pPrivate_data Client private data. It is a pointer to an #MSM_MFS_PRIVATE_DATA structure
               or a null pointer.
      @param[in] pPartition the partition where to create the shrec {SIZENULL SIZECONST(255)}
      @param[out] pVFile_handle - handle to the created vfile

      @retval #MSM_MFS_STATUS_OK on success
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_CreateBDLVFile(uint32_t                    options,
                                        const MSM_MFS_PRIVATE_DATA *pPrivate_data,
                                        const uint8_t              *pPartition,
                                        MSM_MFS_VFILE_HANDLE       *pVFile_handle);

/**   @brief Creates BDL shrec and vfile for import according on a specified disk.

      @param[in] diskHandle - the disk device handle on which to create the shrec and vfile for import.
      @param[in] options - options for the vfile creation
      @param[in] pPrivate_data Client private data. It is a pointer to an #MSM_MFS_PRIVATE_DATA structure
               or a null pointer.
      @param[in] pPartition the partition where to create the shrec {SIZENULL SIZECONST(255)}
      @param[out] pVFile_handle - handle to the created vfile

      @retval #MSM_MFS_STATUS_OK on success
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_CreateBDLVFileByDisk (SYSTEMCOMMON_DEVICE_HANDLE  diskHandle,
                                              uint32_t                     options,
                                              const MSM_MFS_PRIVATE_DATA  *pPrivate_data,
                                              const uint8_t               *pPartition,
                                              MSM_MFS_VFILE_HANDLE        *pVFile_handle);


/**   @brief Creates Smooth Streaming Download shrec and vfile on primary disk.

      @param[in] options - options for the vfile creation
      @param[in] pPrivate_data - Client private data. It is a pointer to an #MSM_MFS_PRIVATE_DATA structure
               or a null pointer.
      @param[in] pPartition the partition where to create the shrec {SIZENULL SIZECONST(255)}
      @param[out] pVFile_handle - handle to the created vfile

      @retval #MSM_MFS_STATUS_OK on success
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_CreateSmoothStreamingDownloadVFile(uint32_t                   options,
                                                         const MSM_MFS_PRIVATE_DATA *pPrivate_data,
                                                         const uint8_t              *pPartition,
                                                         MSM_MFS_VFILE_HANDLE       *pVFile_handle);

/**   @brief Creates Smooth Streaming Download shrec and vfile on a specified disk.

      @param[in] diskHandle - the disk device handle on which to create the shrec and vfile.
      @param[in] options - options for the vfile creation
      @param[in] pPrivate_data - Client private data. It is a pointer to an #MSM_MFS_PRIVATE_DATA structure
               or a null pointer.
      @param[in] pPartition the partition where to create the shrec {SIZENULL SIZECONST(255)}
      @param[out] pVFile_handle - handle to the created vfile

      @retval #MSM_MFS_STATUS_OK on success
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_CreateSmoothStreamingDownloadVFileByDisk (SYSTEMCOMMON_DEVICE_HANDLE  diskHandle,
                                                                uint32_t                    options,
                                                                const MSM_MFS_PRIVATE_DATA  *pPrivate_data,
                                                                const uint8_t               *pPartition,
                                                                MSM_MFS_VFILE_HANDLE        *pVFile_handle);


/**   @brief Creates Stream only shrec and vfile on a specified disk.

      @param[in] diskHandle - the disk device handle on which to create the shrec and vfile.
      @param[in] options - options for the vfile creation
      @param[in] pPrivate_data - Client private data. It is a pointer to an #MSM_MFS_PRIVATE_DATA structure
               or a null pointer.
      @param[in] pPartition the partition where to create the shrec {SIZENULL SIZECONST(255)}
      @param[out] pVFile_handle - handle to the created vfile

      @retval #MSM_MFS_STATUS_OK on success
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_CreateStreamOnlyVFileByDisk (SYSTEMCOMMON_DEVICE_HANDLE  diskHandle,
                                                   uint32_t                    options,
                                                   const MSM_MFS_PRIVATE_DATA  *pPrivate_data,
                                                   const uint8_t               *pPartition,
                                                   MSM_MFS_VFILE_HANDLE        *pVFile_handle);

/**   @brief Called to finalise a Stream only Shrec.  It causes the file size to be written to the DB.

      @param[in] vfileHandle - the handle of the Stream only vfile.

      @retval #MSM_MFS_STATUS_OK on success
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_StreamOnlyComplete (MSM_MFS_VFILE_HANDLE vfileHandle);

/** @}
  * End of group belonging
  */




/** @addtogroup MSM_MFS_VFILE_QUERIES
  * The following APIs are vfile query operations.
  *  @{
  */

/**   @brief Gets the position of the vstart relative to the 'relative_to' parameter.

      @param[in] vfile_handle The handle of the vfile.
      @param[in] relative_to The relative position to get the vstart.
      @param[out] pVfile_start The current vstart of the vfile, relative_to field will be set to the value given in the relative_to parameter.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_VFILE_HANDLE when the vfile handle parameter is an invalid handle
      @retval #MSM_MFS_STATUS_INVALID_RELATIVE when the relative parameter has an invalid value
      @retval #MSM_MFS_STATUS_RECORD_NOT_STARTED when the record didn't really start
      @retval other error status when another error occurs.
*/

SYSTEM_STATUS MSM_MFS_Vfile_GetStart (MSM_MFS_VFILE_HANDLE  vfile_handle,
                                      MSM_REF_POINT         relative_to,
                                      MSM_VFILE_POSITION   *pVfile_start);

/**   @brief Gets the position of the vend relative to the 'relative_to' parameter.

      @param[in] vfile_handle The handle of the vfile.
      @param[in] relative_to The relative position to get the vend.
      @param[out] pVfile_end The current vend of the vfile, relative_to field will be set to the value given in the relative_to parameter.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_VFILE_HANDLE when the vfile handle parameter is an invalid handle
      @retval #MSM_MFS_STATUS_INVALID_RELATIVE when the relative parameter has an invalid value
      @retval #MSM_MFS_STATUS_RECORD_NOT_STARTED when the record didn't really start
      @retval other error status when another error occurs.
*/

SYSTEM_STATUS MSM_MFS_Vfile_GetEnd (MSM_MFS_VFILE_HANDLE    vfile_handle,
                                    MSM_REF_POINT           relative_to,
                                    MSM_VFILE_POSITION     *pVfile_end);


/**   @brief Gets the shrec locator of the vfile.

      @param[in] vfile_handle The handle of the vfile.
      @param[out] pShrec_locator The locator of the shrec to which the vfile belongs.
      This locator will be destroyed by MSM when vfile is closed.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_VFILE_HANDLE when the vfile handle parameter is an invalid handle
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_Vfile_GetShrec (MSM_MFS_VFILE_HANDLE  vfile_handle,
                                 SYSTEMLOCATOR_Handle       *pShrec_locator);


/**   @brief Gets the total disk size occupied by a vfile, and the number of bytes from the total that are shared
      with other vfiles.

      If a vfile is currently being recorded, then the value is true for the exact moment of the call and may not be exact.

      @param[in] vfile_handle The handle of the vfile.
      @param[in] op_size - The operation(s) to perform
        E_MSM_MFS_SIZE_OPERATIONS_TOTAL returns the size of the given vfile in the out param pTotal_bytes
        E_MSM_MFS_SIZE_OPERATIONS_SHARED returns the shared size of the given vfile with the other vfiles in the shrec
                                           in the out param pShared_bytes.
        E_MSM_MFS_SIZE_OPERATIONS_ALL returns the total size and the shared part size.
      @param[out] pTotal_bytes total disk size occupied by a vfile
      @param[out] pShared_bytes The number of bytes from the total that are shared
      with other vfiles.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_VFILE_HANDLE when the vfile handle parameter is an invalid handle
      @retval #MSM_MFS_STATUS_RECORD_NOT_STARTED when the record didn't really start
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_Vfile_GetSizeBytes(MSM_MFS_VFILE_HANDLE       vfile_handle,
                                         MSM_MFS_SIZE_OPERATIONS    op_size,
                                         xint64_t                  *pTotal_bytes,
                                         xint64_t                  *pShared_bytes);

/**   @brief Gets the total disk size occupied by a set of vfiles.

      If a vfile is currently being recorded, then the value is true for the exact moment of the call and may not be exact.

      @param[in] pVfile_locators Array of vfiles, identified by their locator. {SIZEPARAM(num_locators) SIZECONST(UNDEFINED)}
      @param[in] num_locators Number of locators in array.
      @param[in] op_list_size #E_MSM_MFS_LIST_SIZE_OPERATIONS_SUM for simple sum;
                           #E_MSM_MFS_LIST_SIZE_OPERATIONS_UNION count shared content only once
      @param[out] pTotal_bytes total disk size occupied by the set of vfiles.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_LOCATOR when one or more of the vfile referred to by the locators in the array does not exist in the system.
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_Vfile_GetListSizeBytes(const SYSTEMLOCATOR_Handle     *pVfile_locators,
                                             unsigned int                   num_locators,
                                             MSM_MFS_LIST_SIZE_OPERATIONS   op_list_size,
                                             xint64_t                       *pTotal_bytes);


/**   @brief Returns the duration of a vfile.

      The function returns the duration of a vfile according its locator.

      @param[in] vfile_locator the locator of the vfile.
      @param[out] pDuration the duration of the vfile in msecs.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_LOCATOR when the locator doesn't exist or is invalid
      @retval #MSM_MFS_STATUS_RECORD_NOT_STARTED when the record didn't really start.
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_Vfile_GetDuration_By_Locator (const SYSTEMLOCATOR_Handle           vfile_locator,
                                                    xint64_t                                *pDuration);



/**   @brief Returns the duration of a vfile.

      The function returns the duration of a vfile according its handle.

      @param[in] vfile_handle the handle of the vfile.
      @param[out] pDuration the duration of the vfile in msecs.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_VFILE_HANDLE when the handle doesn't exist or is invalid.
      @retval #MSM_MFS_STATUS_RECORD_NOT_STARTED when the record didn't really start.
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_Vfile_GetDuration_By_Handle (const MSM_MFS_VFILE_HANDLE            vfile_handle,
                                                   xint64_t                             *pDuration);




/**   @brief Convert an offset from a unit to a/several unit(s).

      @param[in] vfile_locator the locator of the vfile
      @param[in] from_unit The unit of the offset, into pPosition, to convert. Only one unit can be given.
                            (The other fields in pPosition should be treated as invalid)
      @param[in] from_ref_point The ref point if from_unit is vfile offset.
      @param[in] to_units  A bitmask of all the units in which the given offset should be converted.
      @param[in] to_ref_point The ref point if to_units is vfile offset.
      @param[in,out] pPosition contains the offset to convert as well as the result of the conversion.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_LOCATOR when the locator doesn't exist or is invalid
      @retval #MSM_MFS_STATUS_RECORD_NOT_STARTED when the record didn't really start
      @retval other error status when another error occurs.
 */
SYSTEM_STATUS MSM_MFS_VFile_Convert(const SYSTEMLOCATOR_Handle              vfile_locator,
                                    MSM_UNITS                               from_unit,
                                    MSM_REF_POINT                           from_ref_point,
                                    MSM_UNITS                               to_units,
                                    MSM_REF_POINT                           to_ref_point,
                                    MSM_POSITION                           *pPosition);


/**   @brief Returns the vfile information relevant to the last truncation or reboot.

      @param[in] vfile_locator - the locator of the vfile.
      @param[out] pVfile_info  - struct which contains the vfile info
                                 of the specified vfile

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_LOCATOR when the locator doesn't exist or is invalid
      @retval other error status when another error occurs.
 */
SYSTEM_STATUS MSM_MFS_VFile_GetInfo (SYSTEMLOCATOR_Handle            vfile_locator,
                                     MSM_MFS_VFILE_INFO             *pVfile_info);


/**   @brief Returns if a vfile exists.

      The functions returns if the vfile, identified by its locator, exists.

      If the client wants to check if the shrec exists, for better performance it should
      only call MSM_MFS_Vfile_GetInfo, because this function
      also returns the state E_MSM_MFS_VFILE_STATE_NOT_EXIST.
      Nevertheless, the API allows making two separate calls if it is more convenient for the MFS client, but
      the API should take the performance impact into account.


      @param[in] vfile_locator - The locator of the vfile.
      @param[out] pIsExist -  Boolean which return the answer: XTRUE means that the vfile exists, XFALSE means the vfile does not exist.

      @retval #MSM_MFS_STATUS_OK on success
      @retval other error status when another error occurs.

*/
SYSTEM_STATUS MSM_MFS_Vfile_IsExist(SYSTEMLOCATOR_Handle        vfile_locator,
                                    bool                    *pIsExist);

/**   @brief Returns if a vfile is empty or not.

      The functions returns if the vfile, identified by its handle, is empty or not.

      @param[in] vfile_handle - The handle of the vfile.
      @param[out] pIsCompleteHole -  Boolean which returns: 'true' means that the vfile is a complete hole,
                                     'false' if not.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_VFILE_HANDLE when the handle doesn't exist or is invalid
      @retval other error status when another error occurs.

*/
SYSTEM_STATUS MSM_MFS_Vfile_IsCompleteHole (MSM_MFS_VFILE_HANDLE        vfile_handle,
                                            bool                       *pIsCompleteHole);

/**   @brief Change the status of a query/temp vfile to permanent vfile.

      @param[in] vfile_handle - The handle of the vfile.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_NO_PERMISSIONS when the handle is read-only
      @retval #MSM_MFS_STATUS_INVALID_VFILE_HANDLE when the handle doesn't exist or is invalid
      @retval other error status when another error occurs.
 */
SYSTEM_STATUS MSM_MFS_VFile_ChangeToPermanent(MSM_MFS_VFILE_HANDLE  vfile_handle);


/**   @brief Unreference all the vfiles.
             This is the first function that is called in the process of synchronizing MFS and its clients during
             planner rebuild. After this call, MSM_MFS_VFile_IncrementReference() should be called for each
             vfile in PCAT. This process is finished by calling MSM_MFS_VFile_DeleteAllUnReferenced().

      @retval #MSM_MFS_STATUS_OK on success
      @retval error status when error occurs.
 */
SYSTEM_STATUS MSM_MFS_VFile_ResetAllReferences(void);


/**   @brief Set that the vfile was referenced by the MSM client.

      @param[in] vfile_locator - The vfile locator handle.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_INVALID_LOCATOR when the locator doesn't exist or is invalid
      @retval other error status when another error occurs.
 */
SYSTEM_STATUS MSM_MFS_VFile_IncrementReference(SYSTEMLOCATOR_Handle          vfile_locator);


/**   @brief Delete all the vfiles which were not referenced.

      @retval #MSM_MFS_STATUS_OK on success
      @retval error status when error occurs.
 */
SYSTEM_STATUS MSM_MFS_VFile_DeleteAllUnReferenced(void);


/**   @brief Delete all the shrecs and vfiles which
      are corrupted (if the client registered
      to the deleted shrec listener, it will not get
      notification about a corrupted shrec which is deleted).

      @retval #MSM_MFS_STATUS_OK on success
      @retval error status when error occurs.
 */
SYSTEM_STATUS MSM_MFS_DeleteAllCorrupted(void);

/** @brief Gets the range/span for the position specified and whether it is in a GC hole or not.
    @param[in]  vfile_locator   - The vfile locator for which to get the span.
    @param[in]  pPosition       - The position for which to perform the request.
    @param[in]  units           - The units of the position.
    @param[out] pIsGc           - True if the given position in in a hole, false otherwise.
    @param[out] pStartTime      - If pIsGc=true, this is the start (in msec) of the hole,
                                  otherwise this is either vstart or the start of the valid segment.
    @param[out] pEndTime        - If pIsGc=true, this is the first position after the hole,
                                  otherwise this is vend or the first position of the valid segment
                                  after the hole. (time in msecs)
    @param[out] pReqStatus      - A bitmask which reports BOF/EOF or both. BOF means that pStart=vstart,
                                  EOF means that pEnd=vend.

    All output params are optional pass NULL if not required.

    @return #MSM_MFS_STATUS_OK on success
    @return #MSM_MFS_STATUS_OUT_OF_VFILE_BOUND when the given position is out of the vfile.
    @return other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_VFile_GetSpan (
                SYSTEMLOCATOR_Handle vfile_locator,
                const MSM_POSITION *pPosition,
                MSM_UNITS units,
                bool *pIsGc,
                xint64_t *pStartTime,
                xint64_t *pEndTime,
                MSM_MFS_REQUEST_STATUS *pReqStatus);

/** @brief Removes the AV content of a Vfile and Reset the Vfile and the SHREC data to just prior the import of the index has started.
    @param[in]  vfile_locator   - The vfile locator for which to remove the content.

    @return #MSM_MFS_STATUS_OK on success
    @return other error status when another error occurs.
*/

/** @brief Gets the range/span for the position specified and whether it is in a GC hole or not.
    @param[in]  vfile_locator   - The vfile locator for which to get the span.
    @param[in]  pPosition       - The position for which to perform the request.
    @param[in]  units           - The units of the position.
    @param[out] pIsGc           - True if the given position in in a hole, false otherwise.
    @param[out] pStartBytes     - If pIsGc=true, this is the start (in bytes) of the hole,
                                  otherwise this is either vstart or the start of the valid segment.
    @param[out] pStartTime      - If pIsGc=true, this is the start (in msec) of the hole,
                                  otherwise this is either vstart or the start of the valid segment.
    @param[out] pEndBytes        - If pIsGc=true, this is the first position after the hole,
                                  otherwise this is vend or the first position of the valid segment
                                  after the hole. (in bytes)                                                                    
    @param[out] pEndTime        - If pIsGc=true, this is the first position after the hole,
                                  otherwise this is vend or the first position of the valid segment
                                  after the hole. (time in msecs).
    @param[out] pReqStatus      - A bitmask which reports BOF/EOF or both. BOF means that pStart=vstart,
                                  EOF means that pEnd=vend.

    All output params are optional pass NULL if not required.

    @return #MSM_MFS_STATUS_OK on success
    @return #MSM_MFS_STATUS_OUT_OF_VFILE_BOUND when the given position is out of the vfile.
    @return other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_VFile_GetSpanEx (SYSTEMLOCATOR_Handle vfile_locator,
                                     const MSM_POSITION *pPosition,
                                     MSM_UNITS units,
                                     bool *pIsGc,
                                     xint64_t *pStartBytes,    
                                     xint64_t *pStartTime,
                                     xint64_t *pEndBytes,                                     
                                     xint64_t *pEndTime,
                                     MSM_MFS_REQUEST_STATUS *pReqStatus);

SYSTEM_STATUS MSM_MFS_VFile_RemoveContent(SYSTEMLOCATOR_Handle vfile_locator);

/** @brief Returns the import vfile working directory.
    @param[in]  vfile_handle - handle of the import vfile.
    @param[in]  buffer_size - minimum size of the working_dir buffer of the caller.    
    @param[out]  working_dir - Pointer to a buffer to fill with the working directory path of size of at least MFS_MSM_MAX_PATH_BUFFER_SIZE
    @return #MSM_MFS_STATUS_OK on success
    @return other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_VFile_GetWorkingDirPath(MSM_MFS_VFILE_HANDLE  vfile_handle,
                                              uint32_t              buffer_size,
                                              uint8_t         *working_dir);


/** @}
  * End of group belonging
  */


/** @addtogroup MSM_MFS_VFList
  * The following APIs are vfile list operations.
  *  @{
  */

/** @brief Creates a new VFList.

    @param[in] options  A bitmask of options (see MSM_MFS_VCREATE_OPT_*):
                        currently only #MSM_MFS_VCREATE_OPT_TEMP
                        is supported in this function.
    @param[out] pVfile_list_handle  new VFile list handle.
    @retval #MSM_MFS_STATUS_OK on success
    @retval error status when error occurs.
 */
SYSTEM_STATUS MSM_MFS_VFList_Create (uint32_t options, MSM_MFS_VFLIST_HANDLE *pVfile_list_handle);



/** @brief Opens a VFList for operations.

    @param[in] vfile_list_locator The locator of the VFList.
    @param[in] file_permission In which permission to open the VFList.
                Only one client can open the VFList with write permissions.
                There are no limits with read permissions.
    @param[out] pVfile_list_handle A unique handle in the MSM_MFS system to the loaded VFList.

    @retval #MSM_MFS_STATUS_OK on success
    @retval #MSM_MFS_STATUS_INVALID_LOCATOR when the VFList referred to by the locator does not exist in the system.
    @retval #MSM_MFS_STATUS_ALREADY_OPEN_IN_WRITE if it is already opened with write permissions.
    @retval other error status when another error occurs.

    @pre A vfile list exists in the system.
*/
SYSTEM_STATUS MSM_MFS_VFList_Open (SYSTEMLOCATOR_Handle     vfile_list_locator,
                                   MSM_MFS_FILE_PERMISSION  file_permission,
                                   MSM_MFS_VFLIST_HANDLE    *pVfile_list_handle);


/** @brief Closes a VFList when no longer needed.

    @param[in] vfile_list_handle The handle of the VFList.

    @retval #MSM_MFS_STATUS_OK on success
    @retval other error status when another error occurs.

    @post The vfile_list_handle may no longer be used.
*/
SYSTEM_STATUS MSM_MFS_VFList_Close (MSM_MFS_VFLIST_HANDLE vfile_list_handle);


/** @brief Creates a VFList locator from a VFList handle.

    @param[in] vfile_list_handle  VFile list handle.
    @param[out] pVfile_list_locator  VFile list locator.
    @retval #MSM_MFS_STATUS_OK on success
    @retval error status when error occurs.
 */
SYSTEM_STATUS MSM_MFS_VFList_CreateLocator (MSM_MFS_VFLIST_HANDLE vfile_list_handle,
                                            SYSTEMLOCATOR_Handle *pVfile_list_locator);

/** @brief Deletes all vfiles in VFList and then deletes the VFList.

    @param[in] vfile_list_locator  VFile list locator.
    @retval #MSM_MFS_STATUS_OK on success
    @retval error status when error occurs.
 */
SYSTEM_STATUS MSM_MFS_VFList_Delete (SYSTEMLOCATOR_Handle vfile_list_locator);


/** @brief Adds a vfile to the end of a VFList.

    @param[in] vfile_list_handle  VFile list handle.
    @param[in] vfile_locator  VFile locator.
    @retval #MSM_MFS_STATUS_OK on success
    @retval error status when error occurs.
 */
SYSTEM_STATUS MSM_MFS_VFList_AddVfile (MSM_MFS_VFLIST_HANDLE vfile_list_handle, SYSTEMLOCATOR_Handle vfile_locator);


/** @brief Removes a vfile from the VFList without deleting the vfile.

    @param[in] vfile_list_handle  VFile list handle.
    @param[in] vfile_locator  VFile locator.
    @retval #MSM_MFS_STATUS_OK on success
    @retval error status when error occurs.
 */
SYSTEM_STATUS MSM_MFS_VFList_RemoveVfile (MSM_MFS_VFLIST_HANDLE vfile_list_handle, SYSTEMLOCATOR_Handle vfile_locator);


/** @brief Removes vfile by index from the VFList without deleting the vfile.

    @param[in] vfile_list_handle  VFile list handle.
    @param[in] vfile_index  current index in VFList (starts from 0).
    @retval #MSM_MFS_STATUS_OK on success
    @retval error status when error occurs.
 */
SYSTEM_STATUS MSM_MFS_VFList_RemoveVfileByIndex (MSM_MFS_VFLIST_HANDLE vfile_list_handle, uint32_t vfile_index);


/** @brief Removes all vfiles from the VFList without deleting the vfiles.

    @param[in] vfile_list_handle  VFile list handle.
    @retval #MSM_MFS_STATUS_OK on success
    @retval error status when error occurs.
 */
SYSTEM_STATUS MSM_MFS_VFList_RemoveAllVfiles (MSM_MFS_VFLIST_HANDLE vfile_list_handle);


/** @brief Get the count of vfiles in the VFList.

    @param[in] vfile_list_handle  VFile list handle.
    @param[out] pVfile_count  Current count of VFiles in the VFList.
    @retval #MSM_MFS_STATUS_OK on success
    @retval error status when error occurs.
 */
SYSTEM_STATUS MSM_MFS_VFList_GetVfileCount (MSM_MFS_VFLIST_HANDLE vfile_list_handle, uint32_t *pVfile_count);


/** @brief Get vfile index and count in a VFList.

    @param[in] vfile_list_handle  VFile list handle.
    @param[in] vfile_handle VFile handle
    @param[out] pIndex  Current index of VFile in the VFList.
    @param[out] pVfile_count  Current count of VFiles in the VFList. (optional can be NULL if not required)
    @retval #MSM_MFS_STATUS_OK on success
    @retval #MSM_MFS_STATUS_OBJECT_NOT_FOUND when vfile is not found in VFList.
    @retval error status when error occurs.
 */
SYSTEM_STATUS MSM_MFS_VFList_GetVfileIndex (MSM_MFS_VFLIST_HANDLE vfile_list_handle, MSM_MFS_VFILE_HANDLE vfile_handle, uint32_t *pIndex, uint32_t *pVfile_count);


/** @brief Opens a vfile at given index and returns a handle.

    @param[in] vfile_list_handle  VFile list handle.
    @param[in] vfile_index  VFile index (starts from 0).
    @param[in] file_permission In which permission to open the VFList.
        Only one client can open the VFile with write permissions.
        There is no limits with read permissions.
    @param[out] pVfile_handle  Opened VFile handle.
    @retval #MSM_MFS_STATUS_OK on success
    @retval #MSM_MFS_STATUS_ALREADY_OPEN_IN_WRITE if it is already opened with write permissions.
    @retval error status when error occurs.
 */
SYSTEM_STATUS MSM_MFS_VFList_OpenVfileByIndex (MSM_MFS_VFLIST_HANDLE vfile_list_handle, uint32_t vfile_index,
                                               MSM_MFS_FILE_PERMISSION file_permission,
                                               MSM_MFS_VFILE_HANDLE *pVfile_handle);


/** @brief Gets locator of a vfile at given index.  The caller is responsible for deleting this locator.

    @param[in] vfile_list_handle  VFile list handle.
    @param[in] vfile_index  VFile index (starts from 0).
    @param[out] pVfile_locator  VFile locator.
    @retval #MSM_MFS_STATUS_OK on success
    @retval error status when error occurs.
 */
SYSTEM_STATUS MSM_MFS_VFList_GetVfileLocatorByIndex (MSM_MFS_VFLIST_HANDLE vfile_list_handle, uint32_t vfile_index,
                                                     SYSTEMLOCATOR_Handle *pVfile_locator);


/** @brief Get total duration of all vfiles in the list.

    @param[in] vfile_list_handle  VFile list handle.
    @param[out] pDuration  Duration (in milliseconds).
    @retval #MSM_MFS_STATUS_OK on success
    @retval error status when error occurs.
 */
SYSTEM_STATUS MSM_MFS_VFList_GetDuration (MSM_MFS_VFLIST_HANDLE vfile_list_handle, xint64_t *pDuration);


/** @brief Convert an offset from a unit to a/several unit(s).

    @param[in] vfile_list_handle  VFile list handle.
    @param[in] from_unit  The unit of the offset, into pPosition, to convert. Only one unit can be given.
                        (The other fields in pPosition should be treated as invalid)
    @param[in] from_ref_point  The ref point if from_unit is vfile offset.
    @param[in] from_vfile_handle  From vfile handle.
                Must be supplied unless from_unit is MSM_UNIT_VFLIST_*
    @param[in] to_units  A bitmask of all the units in which the given offset should be converted.
               Only allowed to request one OFFSET (not MSM_UNIT_V_OFFSET and MSM_UNIT_VFLIST_OFFSET together).
               Only allowed to request one ABS_POSITION (not MSM_UNIT_ABS_POSITION and MSM_UNIT_VFLIST_ABS_POSITION together).
    @param[in] to_ref_point  The ref point if to_units is vfile offset.
    @param[in,out] pPosition contains the offset to convert as well as the result of the conversion.
    @param[out] pVfile_index VFile index.

    @retval #MSM_MFS_STATUS_OK on success
    @retval other error status when another error occurs.
 */
SYSTEM_STATUS MSM_MFS_VFList_Convert(MSM_MFS_VFLIST_HANDLE     vfile_list_handle,
                                     MSM_UNITS                 from_unit,
                                     MSM_REF_POINT             from_ref_point,
                                     MSM_MFS_VFILE_HANDLE      from_vfile_handle,
                                     MSM_UNITS                 to_units,
                                     MSM_REF_POINT             to_ref_point,
                                     MSM_POSITION              *pPosition,
                                     uint32_t                  *pVfile_index);


/** @brief Get size of all vfiles in the vfile list.

    The op_size can be TOTAL, SHARED or ALL.  If only TOTAL is needed then second vflist handle can be INVALID.
    For SHARED option the sharing is only computed with the vfiles of the second vfile list.
    @param[in] vfile_list_handle  VFile list handle.
    @param[in] vfile_list_handle_to_compare_with  VFile list handle.
    @param[in] op_size  TOTAL, SHARED or ALL.
    @param[out] pTotal_bytes  Total bytes.
    @param[out] pShared_bytes  Shared bytes.
    @retval #MSM_MFS_STATUS_OK on success
    @retval error status when error occurs.
 */
 SYSTEM_STATUS MSM_MFS_VFList_GetSizeBytes(MSM_MFS_VFLIST_HANDLE   vfile_list_handle,
                                           MSM_MFS_VFLIST_HANDLE   vfile_list_handle_to_compare_with,
                                           MSM_MFS_SIZE_OPERATIONS op_size,
                                           xint64_t                *pTotal_bytes,
                                           xint64_t                *pShared_bytes);

/** @brief Make a copy of vfile list and also clone all the vfiles.

    @param[in] vfile_list_handle  VFile list handle.
    @param[in] options  A bitmask of options (see MSM_MFS_VCREATE_OPT_*):
                        #MSM_MFS_VCREATE_OPT_KEEP_REC, means that the new vfile list continue to track the recording.
                        #MSM_MFS_VCREATE_OPT_TEMP, means that the new vfile list is not persistent.
                        #MSM_MFS_VCREATE_OPT_QUERY, means that the new vfile list is for query only.

    @param[out] pNew_vfile_list_handle  New VFile list handle.
    @retval #MSM_MFS_STATUS_OK on success
    @retval error status when error occurs.
 */
SYSTEM_STATUS MSM_MFS_VFList_Clone(MSM_MFS_VFLIST_HANDLE vfile_list_handle,
                                   uint32_t options,
                                   MSM_MFS_VFLIST_HANDLE *pNew_vfile_list_handle);


/** @brief Get the last vfile on a shrec with given source locator that also belongs to specific vflist.

    @param[in] vfile_list_handle  VFile list handle.
    @param[in] source_locator Source locator
    @param[out] vfile_locator  Locator of last vfile (caller responsible to delete locator).
    @retval #MSM_MFS_STATUS_OK on success
    @retval #MSM_MFS_STATUS_OBJECT_NOT_FOUND on if the source locator is not found in the list.
    @retval error status when error occurs.
 */
SYSTEM_STATUS MSM_MFS_VFList_GetLastVfileBySource (MSM_MFS_VFLIST_HANDLE vfile_list_handle, SYSTEMLOCATOR_Handle source_locator, SYSTEMLOCATOR_Handle *vfile_locator);


/** @brief Search all shrecs with a given source that have any vfile in the given vfile list.

    @param[in] vfile_list_handle  VFile list handle.
    @param[in] source_locator Source locator
    @param[in,out] shrec_locator_array - client allocated array for handle storage (caller to delete locators).  Parameter can be NULL to get the array size.
    @param[in,out] array_size Shrec locator array size.
    @retval #MSM_MFS_STATUS_OK on success
    @retval #MSM_MFS_STATUS_INSUFFICIENT_STORAGE if locator array is not the required size for the locator handles - array_size will have the required size.
    @retval error status when error occurs.
 */
SYSTEM_STATUS MSM_MFS_VFList_GetShrecsBySource (MSM_MFS_VFLIST_HANDLE vfile_list_handle, SYSTEMLOCATOR_Handle source_locator, SYSTEMLOCATOR_Handle *shrec_locator_array, uint32_t *array_size);




/** @}
  * End of group belonging
  */

  
/** @brief Discovers if a regular or legacy type shrec needs to have the source locator updated.

    @param[out] isRequired  True if an update is required, false if not.
    @retval #MSM_MFS_STATUS_OK on success
    @retval error status when error occurs.
*/
SYSTEM_STATUS MSM_MFS_IsSourceLocatorUpdateRequired(bool *isRequired);


/** @brief Returns the shrec working directory.
    @param[in]  locator - shrec or vfile locator
    @param[in]  buffer_size - minimum size of the working_dir buffer of the caller.    
    @param[out] working_dir - Pointer to a buffer to fill with the working directory path of size of at least MFS_MSM_MAX_PATH_BUFFER_SIZE
    @return #MSM_MFS_STATUS_OK on success
    @return other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_GetWorkingDirPath(SYSTEMLOCATOR_Handle  locator,
                                        uint32_t              buffer_size,
                                        uint8_t               *working_dir);


/** @addtogroup MSM_MFS_DISK_MIGRATION
  * The following APIs are used in the scope of the legacy XTV STBs disk data migration.
  *  @{
  */

/**   @brief Open a transaction in the MFS DB.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_NOT_SUPPORTED if LEGACY_MIGRATION isn't defined
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_OpenDBTransaction (void);


/**   @brief Close a transaction in the MFS DB.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_NOT_SUPPORTED if LEGACY_MIGRATION isn't defined
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_CloseDBTransaction (void);

/**   @brief Create a new MFS entry based on an existent legacy content.

      @param[in] pDirName       - The legacy directory name for which to create an entry in MFS DB. {SIZENULL SIZECONST(255)}
      @param[in] pPartitionName - the partition where the directory is located. {SIZENULL SIZECONST(255)}
      @param[out] pVfile_handle - the handle of the created vfile for the legacy entry

      The client should close the vfile handle after use.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_NOT_SUPPORTED if LEGACY_MIGRATION isn't defined
      @retval other error status when another error occurs.
*/

SYSTEM_STATUS MSM_MFS_CreateNewEntry (const uint8_t               *pDirName,
                                      const uint8_t               *pPartitionName,
                                      MSM_MFS_VFILE_HANDLE        *pVfile_handle);


/**   @brief Empties all MFS tables in DB.  It doesn't remove any content directories.
             This function should be called before migration process in order to start migration process with empty database.

      @retval #MSM_MFS_STATUS_OK on success
      @retval #MSM_MFS_STATUS_NOT_SUPPORTED if LEGACY_MIGRATION isn't defined
      @retval other error status when another error occurs.
*/

SYSTEM_STATUS MSM_MFS_EmptyDatabase(void);

/** @}
  * End of group belonging
  */




#endif /* COMP_IF_H_ */

/* ICD RULE - must have final whitespace at end of header (and source files) */
