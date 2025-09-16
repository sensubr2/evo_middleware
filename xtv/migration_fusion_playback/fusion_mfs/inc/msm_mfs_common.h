/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef MSM_MFS_COMMON_H_
#define MSM_MFS_COMMON_H_


/** @addtogroup MSM_MFS_COMMON_DATATYPES
  * The following typedefs and definitions belong to group MSM_MFS_COMMON
  *  @{
  */

/** @brief MSM_MFS_STATUS different values */
enum MSM_MFS_STAT_VAL
{
    MSM_MFS_STAT_VAL_OK = 0,
    MSM_MFS_STAT_VAL_ERROR,
    MSM_MFS_STAT_VAL_INVALID_SHREC_HANDLE,
    MSM_MFS_STAT_VAL_MAX_SHREC_REACHED,
    MSM_MFS_STAT_VAL_MAX_SHREC_HANDLES_REACHED,
    MSM_MFS_STAT_VAL_SHREC_NOT_OPEN_FOR_RECORD,
    MSM_MFS_STAT_VAL_INVALID_VFILE_HANDLE,
    MSM_MFS_STAT_VAL_MAX_VFILE_REACHED,
    MSM_MFS_STAT_VAL_MAX_VFILE_HANDLES_REACHED,
    MSM_MFS_STAT_VAL_VFILE_NOT_CLOSED,
    MSM_MFS_STAT_VAL_INVALID_RELATIVE,
    MSM_MFS_STAT_VAL_OUT_OF_VFILE_BOUND,
    MSM_MFS_STAT_VAL_INVALID_LOCATOR,
    MSM_MFS_STAT_VAL_CAN_NOT_CREATE_SHREC,
    MSM_MFS_STAT_VAL_OUT_OF_SHREC_BOUND,
    MSM_MFS_STAT_VAL_ALREADY_OPEN_IN_WRITE,
    MSM_MFS_STAT_VAL_RECORD_NOT_STARTED,
    MSM_MFS_STAT_VAL_VFILE_RECORD_SESSION_NOT_ACTIVE,
    MSM_MFS_STAT_VAL_NO_PERMISSIONS,
    MSM_MFS_STAT_VAL_INVALID_PERMISSION_TYPE,
    MSM_MFS_STAT_VAL_GENERAL_FILE_SYSTEM_ERROR,
    MSM_MFS_STAT_VAL_NOT_SUPPORTED,
    MSM_MFS_STAT_VAL_NOT_IMPLEMENTED,
    MSM_MFS_STAT_VAL_TRUNCATION_ABORT,
    MSM_MFS_STAT_VAL_GC_HOLE_REACHED,
    MSM_MFS_STAT_VAL_MAX_SESSION_REACHED,
    MSM_MFS_STAT_VAL_INVALID_SESSION_HANDLE,
    MSM_MFS_STAT_VAL_INVALID_CLIENT_ID,
    MSM_MFS_STAT_VAL_INVALID_NAME,
    MSM_MFS_STAT_VAL_ALREADY_OPEN,
    MSM_MFS_STAT_VAL_OBJECT_NOT_FOUND,
    MSM_MFS_STAT_VAL_NOT_READY,
    MSM_MFS_STAT_VAL_INVALID_VFLIST_HANDLE,
    MSM_MFS_STAT_VAL_INSUFFICIENT_STORAGE
};



/** @}
  * End of group belonging
  */

#endif /* COMP_IF_H_ */

/* ICD RULE - must have final whitespace at end of header (and source files) */
