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

#ifndef MFS_STUBS_H_
#define MFS_STUBS_H_


/* ICD Rule - comp_common.h file always includes comp_common.h */
#include "msm_mfs.h"



/**   @brief Starts a recording session for the shrec.

      Starts a recording session for a shrec, recording connection may be created for that shrec only after a session has been started.

      @param[in] shrec_handle The shrec handle

      @return #MSM_MFS_STATUS_OK on success,
      @return #MSM_MFS_STATUS_INVALID_SHREC_HANDLE when the shrec handle parameter does not refer to an open shrec.
      @return #MSM_MFS_STATUS_SHREC_NOT_OPEN_FOR_RECORD when SHREC is open but not for recording,
      @return #MSM_MFS_STATUS_NO_PERMISSIONS if the shrec_handle is not a handle with write permissions,
      @return other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_Shrec_StartRecordSession (MSM_MFS_SHREC_HANDLE    shrec_handle);

/**   @brief Notifies MFS that the record is now really running.

      After having started a record session, MFS is notified when the recording is really runnning.
      It is for synchonization purpose.

      @param[in] shrec_handle The shrec handle

      @return #MSM_MFS_STATUS_OK on success,
      @return #MSM_MFS_STATUS_INVALID_SHREC_HANDLE when the shrec handle parameter does not refer to an open shrec.
      @return #MSM_MFS_STATUS_SHREC_NOT_OPEN_FOR_RECORD when SHREC is open but not for recording.
      @return #MSM_MFS_STATUS_NO_PERMISSIONS if the shrec_handle is not a handle with write permissions,
      @return other error status when another error occurs.

      @pre A recording session has been started for that shrec.
*/
SYSTEM_STATUS MSM_MFS_Shrec_RecordSession_Running (MSM_MFS_SHREC_HANDLE shrec_handle);


/**   @brief The recording is stopped for the shrec.

      MFS is notified that the recording should be stopped.

      @param[in] shrec_handle The shrec handle

      @return #MSM_MFS_STATUS_OK on success,
      @return #MSM_MFS_STATUS_INVALID_SHREC_HANDLE when the shrec handle parameter does not refer to an open shrec.
      @return #MSM_MFS_STATUS_SHREC_NOT_OPEN_FOR_RECORD when SHREC is open but not for recording,
      @return #MSM_MFS_STATUS_NO_PERMISSIONS if the shrec_handle is not a handle with write permissions,
      @return other error status when another error occurs.

      @pre A recording session has been started for that shrec.
*/
SYSTEM_STATUS MSM_MFS_Shrec_RecordSession_Stopped (MSM_MFS_SHREC_HANDLE shrec_handle);


/**   @brief Ends a recording session for the shrec.

      MFs is notified that the recording session of the specified shrec is now completely closed.

      @param[in] shrec_handle The shrec handle

      @return #MSM_MFS_STATUS_OK on success,
      @return #MSM_MFS_STATUS_INVALID_SHREC_HANDLE when the shrec handle parameter does not refer to an open shrec.
      @return #MSM_MFS_STATUS_SHREC_NOT_OPEN_FOR_RECORD when SHREC is open but not for recording,
      @return #MSM_MFS_STATUS_NO_PERMISSIONS if the shrec_handle is not a handle with write permissions,
      @return other error status when another error occurs.

      @pre A recording session has been started and stopped for that shrec.
*/
SYSTEM_STATUS MSM_MFS_Shrec_EndRecordSession (MSM_MFS_SHREC_HANDLE  shrec_handle);


/**   @brief Starts a playback session for the vfile.

      Starts a playback session for a vfile, playback connection may be created for that vfile only after a session has been started.

      @param[in] vfile_handle The vfile handle

      @return #MSM_MFS_STATUS_OK on success,
      @return #MSM_MFS_STATUS_INVALID_VFILE_HANDLE when the vfile handle parameter is an invalid handle,
      @return other error status when another error occurs.
*/
SYSTEM_STATUS MSM_MFS_Vfile_StartPlaybackSession (MSM_MFS_VFILE_HANDLE  vfile_handle);

/**   @brief Playback session for the vfile is running

      MFS is notified that the playback which has started for the specified vfile is now running

      @param[in] vfile_handle The vfile handle

      @return #MSM_MFS_STATUS_OK on success,
      @return #MSM_MFS_STATUS_INVALID_VFILE_HANDLE when the vfile handle parameter is an invalid handle,
      @return other error status when another error occurs.

      @pre A playback session has been started for that vfile.
*/
SYSTEM_STATUS MSM_MFS_Vfile_PlaybackSession_Running (MSM_MFS_VFILE_HANDLE   vfile_handle);


/**   @brief Playback session for the vfile is stopped.

      MFS is notified that the playback for the specified vfile should be stopped.

      @param[in] vfile_handle The vfile handle

      @return #MSM_MFS_STATUS_OK on success,
      @return #MSM_MFS_STATUS_INVALID_VFILE_HANDLE when the vfile handle parameter is an invalid handle,
      @return other error status when another error occurs.

      @pre A playback session has been started for that vfile.
*/
SYSTEM_STATUS MSM_MFS_Vfile_PlaybackSession_Stopped (MSM_MFS_VFILE_HANDLE   vfile_handle);

/**   @brief Ends a playback session for the vfile.

      MFS is notified that the playback session for the specific vfile is now completely closed.

      @param[in] vfile_handle The vfile handle

      @return #MSM_MFS_STATUS_OK on success,
      @return #MSM_MFS_STATUS_INVALID_VFILE_HANDLE when the vfile handle parameter is an invalid handle,
      @return other error status when another error occurs.

      @pre A playback session has been started and stopped for that vfile.
*/
SYSTEM_STATUS MSM_MFS_Vfile_EndPlaybackSession (MSM_MFS_VFILE_HANDLE    vfile_handle);




#endif /* MFS_STUBS_H_ */

/* ICD RULE - must have final whitespace at end of header (and source files) */
