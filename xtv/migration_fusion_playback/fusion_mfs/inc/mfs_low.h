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

#ifndef MFS_LOW_H_
#define MFS_LOW_H_

/** @addtogroup MFS_LOW_DESCRIPTION
  * The following is the high level description of the functionality of the MFS_LOW module.
  *  @{
    The MFS_LOW_H module defines the API between MFS and its low level clients MDI and XTVFS.
    One of the principal function of the MFS_LOW is to provide to MDI and XTVFS the boundaries
    of the vfiles.

    The main power of using the vfile abstraction is that it allows multiple business entities to overlap each
    other in their use of the media stream, while at the same time being totally independent.
*/
/** @}
  * End of group belonging
  */


#include "msm_mfs.h"
#include "xtvtypes.h" /* this should be the last in the list as it redefines X_OK. */

/** @addtogroup MFS_LOW_DATATYPES
  * The following typedefs and definitions belong to group MFS_LOW
  *  @{
  */

/** @brief session handle
*/
typedef XULONG      MFS_LOW_SESSION_HANDLE;

/** @brief the invalid value of a session handle
*/
#define MFS_LOW_SESSION_HANDLE_ILLEGAL (0xFFFFFFFF)

/** @brief the invalid value of XI64 high bytes
*/
#define MFS_LOW_XI64_HIGH_INVALID_VAL (0x7FFFFFFF)

/** @brief the invalid value of XI64 low bytes
*/
#define MFS_LOW_XI64_LOW_INVALID_VAL (0xFFFFFFFF)

/** @brief the max size of a path
*/
#define MFS_LOW_MAX_PATH_SIZE                  MFS_MSM_MAX_PATH_BUFFER_SIZE

/** @brief the type of the path use in the API.
*/
typedef XCHAR           MFS_LOW_FILE_PATH[MFS_LOW_MAX_PATH_SIZE]; /*{SIZENULL SIZECONST (MFS_LOW_MAX_PATH_SIZE)} */

/** @brief the max size of an internal file name
*/
#define MFS_LOW_MAX_FILE_NAME                  64U

/** @brief the type of the file name use in the API.
*/
typedef XCHAR           MFS_LOW_FILE_NAME[MFS_LOW_MAX_FILE_NAME]; /*{SIZENULL SIZECONST (MFS_LOW_MAX_FILE_NAME)} */


/** @brief Define a specific status for this API of type SYSTEM_STATUS
*/
typedef SYSTEM_STATUS   MFS_LOW_STATUS;

/** @brief MSM_MFS_STATUS different values
           This enum is temporary only, it will be removed
           when all the components will be updated.
*/
enum
{
    MFS_LOW_STATUS_OK = MSM_MFS_STATUS_OK,
    MFS_LOW_STATUS_ERROR = MSM_MFS_STATUS_ERROR,
    MFS_LOW_STATUS_MAX_SESSION_REACHED = MSM_MFS_STATUS_MAX_SESSION_REACHED,
    MFS_LOW_STATUS_INVALID_SESSION_HANDLE = MSM_MFS_STATUS_INVALID_SESSION_HANDLE,
    MFS_LOW_STATUS_INVALID_CLIENT_ID = MSM_MFS_STATUS_INVALID_CLIENT_ID,
    MFS_LOW_STATUS_INVALID_NAME = MSM_MFS_STATUS_INVALID_NAME,
    MFS_LOW_STATUS_ALREADY_OPEN = MSM_MFS_STATUS_ALREADY_OPEN
};



/** @brief MFS_LOW_CLIENT_ID different values */

typedef enum MFS_LOW_CLIENT_ID_
{
    MFS_LOW_CLIENT_ID_INVALID = 0,
    MFS_LOW_CLIENT_ID_MDI,
    MFS_LOW_CLIENT_ID_MS,
    MFS_LOW_CLIENT_ID_LAST
}MFS_LOW_CLIENT_ID;



/** @brief MFS_LOW_SESSION_TYPE different values */

typedef enum MFS_LOW_SESSION_TYPE_
{
    MFS_LOW_SESSION_TYPE_INVALID = 0,
    MFS_LOW_SESSION_TYPE_RECORDING,
    MFS_LOW_SESSION_TYPE_PLAYBACK,
    MFS_LOW_SESSION_TYPE_LAST
}MFS_LOW_SESSION_TYPE;



/** @brief MFS_LOW_FILE_TYPE different values */

typedef enum MFS_LOW_FILE_TYPE_
{
    MFS_LOW_FILE_TYPE_INVALID = 0,
    MFS_LOW_FILE_TYPE_SHREC,
    MFS_LOW_FILE_TYPE_VFILE,
    MFS_LOW_FILE_TYPE_DATA,
    MFS_LOW_FILE_TYPE_LAST
}MFS_LOW_FILE_TYPE;

/** @brief bit mask for MFS_LOW_REQUEST_STATUS */
#define MFS_LOW_REQUEST_STATUS_INVALID  (0U)
#define MFS_LOW_REQUEST_STATUS_BOF      (1U)
#define MFS_LOW_REQUEST_STATUS_EOF      (2U)
/* For backward compatibility - remove it later */
#define MFS_LOW_REQUEST_STATUS_LAST     (3U)

typedef XULONG  MFS_LOW_REQUEST_STATUS;




/**
 * @brief Types of BDL acquisition status
 */
typedef enum MSM_MFS_ACQ_STATUS_
{
    MSM_MFS_ACQ_STATUS_UNDEF = 0,           /*!< @brief Invalid value (don't use it) */
    MSM_MFS_ACQ_STATUS_EMPTY,               /*!< @brief CE recording is empty */
    MSM_MFS_ACQ_STATUS_PARTIAL,             /*!< @brief CE is partially recorded */
    MSM_MFS_ACQ_STATUS_COMPLETED,           /*!< @brief CE is completely recorded */
    MSM_MFS_ACQ_STATUS_IN_PROGRESS,         /*!< @brief CE acquisition is in progress */
    MSM_MFS_ACQ_STATUS_CORRUPTED,           /*!< @brief CE is corrupted */
    MSM_MFS_ACQ_STATUS_LAST                 /*!< @brief Last value (don't use it)*/
} MSM_MFS_ACQ_STATUS;


/** @}
  * End of group belonging
  */



/** @addtogroup MFS_LOW_INTERFACE
  * The following component interface belongs to the MFS_LOW group as described in the system architecture document.
  *  @{
  */

/** @addtogroup MFS_LOW_CONSTRUCTORS
  * The following APIs are used for initializing and terminating the MFS LOW.

  *  @{
  */

/** @}
  * End of group belonging
  */

/** @addtogroup MFS_LOW_MGMT
  * The following APIs are operations performed for management - open a session, close a session
  * and other operations.
  *  @{
  */



/**   @brief Open a new session with a specified client.

    The returned session handle is unique in the system until MFS_LOW_MGMT_CloseSession() is called for it.

     @param[in] file_name - The name of the file (shrec or vfile) for which to open the session. {SIZENULL SIZECONST(MFS_LOW_MAX_FILE_NAME)}
     @param[in] client_id - The client which asks to open the session (MDI or FS).
     @param[out] pSession_type - the type of the session.
                 If file_name is a shrec name, session_type = MFS_LOW_SESSION_TYPE_RECORDING,
                 If file_name is a vfile name, session_type = MFS_LOW_SESSION_TYPE_PLAYBACK,
     @param[out] pSession_handle - The handle of the session.

     @return #MSM_MFS_STATUS_OK on success
     @return #MSM_MFS_STATUS_MAX_SESSION_REACHED when the maximum number of opened session in the system is reached.
     @return #MSM_MFS_STATUS_INVALID_NAME when the given name is invalid.
     @return #MSM_MFS_STATUS_INVALID_CLIENT_ID when the given client_id is invalid.
     @return #MSM_MFS_STATUS_ALREADY_OPEN if the same client already opened the same session.
     @return other error status when another error occurs.

*/
SYSTEM_STATUS MFS_LOW_MGMT_OpenSession(const MFS_LOW_FILE_NAME  file_name,
                                       MFS_LOW_CLIENT_ID        client_id,
                                       MFS_LOW_SESSION_TYPE    *pSession_type,
                                       MFS_LOW_SESSION_HANDLE  *pSession_handle);


/**   @brief Close the session for a specified handle.

    The function is called in order to close the session of the specified session_handle.

     @param[in] session_handle. The handle of the session to close.
     @param[in] client_id. The client which closes the session.

     @return #MSM_MFS_STATUS_OK on success
     @return #MSM_MFS_STATUS_INVALID_SESSION_HANDLE when the given session handle is invalid and doesn't match to an existant session.
     @return other error status when another error occurs.

*/
SYSTEM_STATUS MFS_LOW_MGMT_CloseSession(MFS_LOW_SESSION_HANDLE     session_handle,
                                        MFS_LOW_CLIENT_ID          client_id);


/**   @brief The client (MSM_CTRL) notifies MFS that the shrec is running.

    The clients of MFS (MSM_CTRL) calls this function to notify MFS that the specified
    shrec is running.

     @param[in] shrec_locator. The locator of the shrec.

     @return #MSM_MFS_STATUS_OK on success
     @return #MSM_MFS_STATUS_INVALID_LOCATOR if the shrec locator is wrong.
     @return other error status when another error occurs.

*/
SYSTEM_STATUS MFS_LOW_MGMT_Report_Running(SYSTEMLOCATOR_Handle   shrec_locator);


/**   @brief Report the End of a shrec.

    MS reports that the shrec which was in recording has now stopped.

     @param[in] session_handle. The session_handle for which the size is reported.
     @param[in] endByte. The end offset in bytes.
     @param[in] endTime. The end offset in msecs.

     @return #MSM_MFS_STATUS_OK on success
     @return #MSM_MFS_STATUS_INVALID_SESSION_HANDLE when the given session handle is invalid or doesn't exist.
     @return other error status when another error occurs.
*/
SYSTEM_STATUS  MFS_LOW_MGMT_Report_End(MFS_LOW_SESSION_HANDLE    session_handle,
                                       XI64                      endByte,
                                       XI64                      endTime);

/**   @brief Truncate a shrec according to shrec locator

     This function is called when it is necessary to truncate the shrec and all its affected vfiles.
     It is used in scenarios before append and after reboot.

     @param[in] shrec_locator. The locator of the srehc which should be truncated.
     @param[in] endByte. The offset in bytes of the truncate point.
     @param[in] endTime. The offset in msecs of the truncate point.

     @return #MSM_MFS_STATUS_OK on success
     @return #MSM_MFS_STATUS_INVALID_LOCATOR when the given locator is not valid.
     @return other error status when another error occurs.
*/
SYSTEM_STATUS  MFS_LOW_MGMT_Truncate (SYSTEMLOCATOR_Handle  shrec_locator,
                                      XI64                  endByte,
                                      XI64                  endTime);


/** @}
  * End of group belonging
  */


/** @addtogroup MFS_LOW_SRVS
  * The following APIs are the services that MFS LOW provides to its clients.
  *  @{
  */


/**   @brief Returns the directory path of a pfile.

    The function returns the directory path for a specified file name.

     @param[in] file_name The name for which to return the path of the directory. {SIZENULL SIZECONST(MFS_LOW_MAX_FILE_NAME)}
     @param[out] dir_path The path of the pfile's directory. {SIZENULL SIZECONST(MFS_LOW_MAX_PATH_SIZE)}

     @return #MSM_MFS_STATUS_OK on success
     @return #MSM_MFS_STATUS_INVALID_NAME when the given name is invalid or doesn't exist.
     @return other error status when another error occurs.

*/
SYSTEM_STATUS  MFS_LOW_SRVS_GetPFile_Directory_ByName(const MFS_LOW_FILE_NAME file_name,
                                                      MFS_LOW_FILE_PATH       dir_path);

/**   @brief Returns the directory path of a pfile.

    The function returns the directory path for a specified session handle.

     @param[in] session_handle The session handle for which to return the
                                path of the directory.
     @param[out] dir_path The path of the pfile's directory. {SIZENULL SIZECONST(MFS_LOW_MAX_PATH_SIZE)}

     @return #MSM_MFS_STATUS_OK on success
     @return #MSM_MFS_STATUS_INVALID_SESSION_HANDLE when the given session handle
              doesn't match to an existant session.
     @return other error status when another error occurs.

*/
SYSTEM_STATUS  MFS_LOW_SRVS_GetPFile_Directory_ByHandle(MFS_LOW_SESSION_HANDLE   session_handle,
                                                       MFS_LOW_FILE_PATH        dir_path);



/**   @brief Returns the stream file path of a pfile.

    The function returns the stream file path for a specified name.

     @param[in] file_name The file name for which to return the stream file path. {SIZENULL SIZECONST(MFS_LOW_MAX_FILE_NAME)}
     @param[out] file_path The path of the pfile's stream file. {SIZENULL SIZECONST(MFS_LOW_MAX_PATH_SIZE)}

     @return #MSM_MFS_STATUS_OK on success
     @return #MSM_MFS_STATUS_INVALID_NAME when the given name is invalid or doesn't exist.
     @return other error status when another error occurs.

*/
SYSTEM_STATUS  MFS_LOW_SRVS_GetPFile_StreamFile_ByName(const MFS_LOW_FILE_NAME  file_name,
                                                       MFS_LOW_FILE_PATH        file_path);


/**   @brief Returns the stream file path of a pfile.

    The function returns the stream file path for a specified session handle.

     @param[in] session_handle The session_handle for which to return the stream file path.
     @param[out] file_path The path of the pfile's stream file.{SIZENULL SIZECONST(MFS_LOW_MAX_PATH_SIZE)}

     @return #MSM_MFS_STATUS_OK on success
     @return #MSM_MFS_STATUS_INVALID_SESSION_HANDLE when the given session handle is invalid or doesn't exist.
     @return other error status when another error occurs.

*/
SYSTEM_STATUS  MFS_LOW_SRVS_GetPFile_StreamFile_ByHandle(MFS_LOW_SESSION_HANDLE    session_handle,
                                                          MFS_LOW_FILE_PATH         file_path);


/**   @brief Returns the type of a file.

    The function returns the type of a file according its file name. The function should answer
    acording internal conventions without access to the DB.

     @param[in] file_name The file_name for which to return the file's type. {SIZENULL SIZECONST(MFS_LOW_MAX_FILE_NAME)}
     @param[out] pFile_type The type of the file.

     @return #MSM_MFS_STATUS_OK on success
     @return #MSM_MFS_STATUS_INVALID_NAME when the given name is invalid or doesn't exist.
     @return other error status when another error occurs.

*/
SYSTEM_STATUS  MFS_LOW_SRVS_CheckName(const MFS_LOW_FILE_NAME  file_name,
                                      MFS_LOW_FILE_TYPE       *pFile_type);





/**   @brief Returns the boundaries of the segment which contains the given offset.

     @param[in] session_handle - The session_handle for which the size is reported.
     @param[in] positionBytes - The position for which to return the segment boundaries.
     @param[out] pStartByte - The start offset of the segment in bytes (if not NULL).
     @param[out] pStartTime - The start offset of the segment in millseconds (if not NULL).
     @param[out] pEndByte - The end offset of the segment in bytes (if not NULL).
     @param[out] pEndTime - The end offset of the segment in millseconds (if not NULL).

     @return #MSM_MFS_STATUS_OK on success
     @return #MSM_MFS_STATUS_INVALID_SESSION_HANDLE when the given session handle doesn't exist.
     @return #MSM_MFS_STATUS_OUT_OF_VFILE_BOUND when the given position is out
             the vfile or within a hole.
     @return other error status when another error occurs.

*/
SYSTEM_STATUS  MFS_LOW_SRVS_Get_Boundaries_BySession(
                                    MFS_LOW_SESSION_HANDLE    session_handle,
                                    XI64                      positionBytes,
                                    XI64                     *pStartByte,
                                    XI64                     *pStartTime,
                                    XI64                     *pEndByte,
                                    XI64                     *pEndTime);



/**   @brief Reserve a specified range.

    The function reserves the requested part of a file (SHREC of VFILE).
    If one of the requested offset or both of them is/are outside the
    vfile boundaries, MFS reserve the maximum according the request.
    In this case a bitmask returns BOF, EOF or both according the case.

     @param[in] session_handle. The session handle for which to reserve the part.
     @param[in] req_start_off. The start offset of the part to reserve (in bytes)
     @param[in] req_end_off. The end offset of the part to reserve (in bytes)
     @param[out] pReq_status - A bitmask which reports BOF/EOF or both.
     @param[out] pStart_reserved_part - The start offset of the part that MFS
                 really reserved. (in bytes)
     @param[out] pEnd_reserved_part - The end offset of the part that MFS
                 really reserved. (in bytes)
     @param[out] pStart_bound The start offset of the vfile (in bytes)
     @param[out] pEnd_bound The end offset of the vfile (in bytes)

     @return #MSM_MFS_STATUS_OK on success
     @return #MSM_MFS_STATUS_INVALID_SESSION_HANDLE when the given session handle doesn't exist.
     @return other error status when another error occurs.

*/
SYSTEM_STATUS  MFS_LOW_SRVS_Request_To_Use_Range(MFS_LOW_SESSION_HANDLE      session_handle,
                                                 XI64                   req_start_off,
                                                 XI64                   req_end_off,
                                                 MFS_LOW_REQUEST_STATUS    *pReq_status,
                                                 XI64                  *pStart_reserved_part,
                                                 XI64                  *pEnd_reserved_part,
                                                 XI64                  *pStart_bound,
                                                 XI64                  *pEnd_bound);


/**   @brief Reserve a specified range.


     @param[in]  vfile_locator  - The vfile locator for which to get the span.
     @param[in]  positionTime   - The position in msecs for which to perform the request.
     @param[out] pIsGc          - True if the given position in in a hole, false otherwise.
     @param[out] pStartTime     - If pIsGc=true, this is the start (in msec) of the hole,
                               otherwise this is either vstart or the start of the valid segment.
     @param[out] pEndTime       - If pIsGc=true, this is the first position after the hole,
                               otherwise this is vend or the first position of the valid segment
                               after the hole .(time in msecs)
     @param[out] pReq_status    - A bitmask which reports BOF/EOF or both. BOF means that pStart=vstart,
                                  EOF means that pEnd=vend.

     @return #MSM_MFS_STATUS_OK on success
     @return #MSM_MFS_STATUS_INVALID_SESSION_HANDLE when the given session handle doesn't exist.
     @return #MSM_MFS_STATUS_OUT_OF_VFILE_BOUND when the given position is out of the vfile.
     @return other error status when another error occurs.

*/
SYSTEM_STATUS  MFS_LOW_SRVS_Get_Span (SYSTEMLOCATOR_Handle        vfile_locator,
                                      XI64                        positionTime,
                                      XBOOL                      *pIsGc,
                                      XI64                       *pStartTime,
                                      XI64                       *pEndTime,
                                      MFS_LOW_REQUEST_STATUS     *pReq_status);


/**  @brief Reserve a specified range.

     @param[in]  vfile_locator  - The vfile locator for which to get the span.
     @param[in]  positionBytes  - The position in bytes for which to perform the request.
     @param[out] pIsGc          - True if the given position in in a hole, false otherwise.
     @param[out] pStartBytes    - If pIsGc=true, this is the start bytes of the hole,
                               otherwise this is either vstart or the start of the valid segment.
     @param[out] pEndBytes      - If pIsGc=true, this is the first position after the hole,
                               otherwise this is vend or the first position of the valid segment
                               after the hole.
     @param[out] pReq_status    - A bitmask which reports BOF/EOF or both. BOF means that pStart=vstart,
                                  EOF means that pEnd=vend.

     @return #MSM_MFS_STATUS_OK on success
     @return #MSM_MFS_STATUS_INVALID_SESSION_HANDLE when the given session handle doesn't exist.
     @return #MSM_MFS_STATUS_OUT_OF_VFILE_BOUND when the given position is out of the vfile.
     @return other error status when another error occurs.

*/
SYSTEM_STATUS  MFS_LOW_SRVS_Get_Span_InBytes (SYSTEMLOCATOR_Handle        vfile_locator,
                                              XI64                        positionBytes,
                                              XBOOL                      *pIsGc,
                                              XI64                       *pStartBytes,
                                              XI64                       *pEndBytes,
                                              MFS_LOW_REQUEST_STATUS     *pReq_status);

/**  @brief Reserve a specified range.

     @param[in]  vfile_locator  - The vfile locator for which to get the span.
     @param[in]  position       - The position in bytes for which to perform the request.
     @param[in]  isPosInBytes   - True if the given position is in bytes, false if position is a time.
     @param[out] pIsGc          - True if the given position is in a hole, false otherwise.
     @param[out] pStartBytes    - If pIsGc=true, this is the start bytes of the hole,
                                  otherwise this is either vstart or the start of the valid segment.
     @param[out] pStartTime     - If pIsGc=true, this is the start (in msec) of the hole,
                                  otherwise this is either vstart or the start of the valid segment.
     @param[out] pEndBytes      - If pIsGc=true, this is the first position after the hole,
                                  otherwise this is vend or the first position of the valid segment
                                  after the hole.
     @param[out] pEndTime       - If pIsGc=true, this is the first position after the hole,
                                  otherwise this is vend or the first position of the valid segment
                                  after the hole. (time in msecs)
     @param[out] pReq_status    - A bitmask which reports BOF/EOF or both. BOF means that pStart=vstart,
                                  EOF means that pEnd=vend.

     @return #MSM_MFS_STATUS_OK on success
     @return #MSM_MFS_STATUS_INVALID_SESSION_HANDLE when the given session handle doesn't exist.
     @return #MSM_MFS_STATUS_OUT_OF_VFILE_BOUND when the given position is out of the vfile.
     @return other error status when another error occurs.
*/
SYSTEM_STATUS  MFS_LOW_SRVS_Get_SpanEx(SYSTEMLOCATOR_Handle        vfile_locator,
                                       XI64                        position,
                                       XBOOL                       isPosInBytes,
                                       XBOOL                      *pIsGc,
                                       XI64                       *pStartBytes,
                                       XI64                       *pStartTime,
                                       XI64                       *pEndBytes,
                                       XI64                       *pEndTime,
                                       MFS_LOW_REQUEST_STATUS     *pReq_status);

/**   @brief Returns the end of the content for a specified session.

    The function returns the end of the content of a specified session.

     @param[in] session_handle. The session handle for which to reserve the part.
     @param[out] pEndBytes      The end of the shrec content in bytes

     @return #MSM_MFS_STATUS_OK on success
     @return #MSM_MFS_STATUS_INVALID_SESSION_HANDLE when the given session handle doesn't exist.
     @return other error status when another error occurs.

*/
SYSTEM_STATUS  MFS_LOW_SRVS_GetEndContentBySession   (MFS_LOW_SESSION_HANDLE     session_handle,
                                                      XI64                      *pEndBytes);

/**   @brief Return the end of the content for a specified shrec locator.

      The function returns the time and offset in bytes of the end of content
      for the specified shrec. Furnthermore, the function returns if the shrec
      has changed from its closed (GC for example which has caused that
      end of shrec != end of content)

      @param[in] shrec_locator -  the locator of the shrec.
      @param[out] pShrec_changed - boolean which says if the the shrec has changed since it was closed.
                 XTRUE - means that the shrec changed since shrec close.
                 XFALSE - means that the shrec didn't change since shrec close.
      @param[out] pTime - the time of the end of content.
      @param[out] pOffset - the offset (in bytes) of the end of content.

      @return #MSM_MFS_STATUS_OK on success,
      @return #MSM_MFS_STATUS_INVALID_LOCATOR if the shrec locator is wrong.
      @return other error status when another error occurs.
*/
SYSTEM_STATUS  MFS_LOW_SRV_GetEndContentByShrecLoc (SYSTEMLOCATOR_Handle         shrec_locator,
                                                    XBOOL                       *pShrec_changed,
                                                    XI64                        *pTime,
                                                    XI64                        *pOffset);


/**   @brief Returns if the specified shrec is in append mode.

      @param[in]    shrec_locator -  the locator of the shrec.
      @param[out]   pIsAppend     - XTRUE = the shrec is append, XFALSE otherwise.

      @return #MSM_MFS_STATUS_OK on success,
      @return #MSM_MFS_STATUS_INVALID_LOCATOR if the vfile locator is wrong.
      @return other error status when another error occurs.

*/
SYSTEM_STATUS  MFS_LOW_SRV_Shrec_IsAppend (SYSTEMLOCATOR_Handle             shrec_locator,
                                           XBOOL                           *pIsAppend);

/**   @brief Checks if two locators belong to the same shrec

    The function returns the boundaries of a SHREC or a vfile according to the specified file name.

     @param[in] shrecLocator - locator of shrec
     @param[in] vfileLocator - locator of vfile
     @param[out] pIsSameShrec - return value

     @return #MSM_MFS_STATUS_OK on success
     @return #MSM_MFS_STATUS_INVALID_LOCATOR when the given locators are not valids
*/
SYSTEM_STATUS  MFS_LOW_SRVS_IsSameShrec(SYSTEMLOCATOR_Handle    shrecLocator,
                                         SYSTEMLOCATOR_Handle   vfileLocator,
                                         bool *pIsSameShrec);

/**   @brief Returns end of vfile

    The function retrieves end of vfile

     @param[in] vfileLocator - vfile locator
     @param[out] pEndTime - end time of the vfile
     @param[out] pEndByte - end byte of the vfile
     @param[out] pIsRecording - indicates if vfile is recording or not

     @return #MSM_MFS_STATUS_OK on success
     @return #MSM_MFS_STATUS_INVALID_LOCATOR when the given locator is not valid
     @return other error status when another error occurs.
*/
SYSTEM_STATUS  MFS_LOW_SRVS_GetVfileEnd(SYSTEMLOCATOR_Handle    vfileLocator,
                                         xint64_t *pEndTime,
                                         xint64_t *pEndByte,
                                         bool *pIsRecording);

/**   @brief Returns end of shrec

    The function retrieves end of shrec

     @param[in] shrecLocator - shrec locator
     @param[out] pEndTime - end time of the shrec
     @param[out] pEndByte - end byte of the shrec

     @return #MSM_MFS_STATUS_OK on success
     @return #MSM_MFS_STATUS_INVALID_LOCATOR when the given locator is not valid
     @return other error status when another error occurs.
*/
SYSTEM_STATUS  MFS_LOW_SRVS_GetShrecEnd(SYSTEMLOCATOR_Handle    shrecLocator,
                                         xint64_t *pEndTime,
                                         xint64_t *pEndByte);


/**   @brief Returns the type of the vfile

     @param[in]  session_handle - the handle of the play session
     @param[out] pIsLegacy     -  XTRUE if the playback is of a legacy recording.
                                  XFASLE otherwise.

     @return #MSM_MFS_STATUS_OK on success
     @return #MSM_MFS_STATUS_INVALID_SESSION_HANDLE when the given session handle doesn't exist.
     @return other error status when another error occurs.
*/
SYSTEM_STATUS MFS_LOW_SRVS_IsLegacy (MFS_LOW_SESSION_HANDLE  session_handle,
                                     XBOOL                  *pIsLegacy);


/**   @brief Returns working directory of the import vfile

      @param[in] vfileHandle - handle of the import vfile
      @param[out] workingDir - working directory for the import

      @return #MSM_MFS_STATUS_OK on success,
      @return other error status when another error occurs.
*/
SYSTEM_STATUS MFS_LOW_GetWorkingDir(MSM_MFS_VFILE_HANDLE vfileHandle,
                                    MFS_LOW_FILE_PATH *workingDir);

/**   @brief Returns path for index files

      @param[in] vfileHandle - handle of the import vfile
      @param[out] indexPath - directory for index files

      @return #MSM_MFS_STATUS_OK on success,
      @return other error status when another error occurs.
*/
SYSTEM_STATUS MFS_LOW_GetPathForIndex(MSM_MFS_VFILE_HANDLE vfileHandle,
                                      MFS_LOW_FILE_PATH *indexPath);

/**   @brief Returns path for index files

      @param[in] vfileHandle - handle of the import vfile
      @param[out] contentPath - directory for index files
    @param[out] pOffset - pointer to the offset point

      @return #MSM_MFS_STATUS_OK on success,
      @return other error status when another error occurs.
*/
SYSTEM_STATUS  MFS_LOW_GetContentFileInfo(MSM_MFS_VFILE_HANDLE vfileHandle,
                                          MFS_LOW_FILE_PATH *contentPath, XI64 * pOffset);


/**   @brief Notifies MFS that the import is complete and vend, pend must be updated

      @param[in] vfileHandle - handle of the import vfile

      @return #MFS_LOW_STATUS_OK on success,
      @return other error status when another error occurs.
*/
SYSTEM_STATUS  MFS_LOW_CompleteImport(MSM_MFS_VFILE_HANDLE vfileHandle);


typedef enum MSM_MFS_INDEX_IMPORT_STATUS_
{
    MSM_MFS_INDEX_IMPORT_NOT_STARTED,
    MSM_MFS_INDEX_IMPORT_RUNNING,
    MSM_MFS_INDEX_IMPORT_SUCCESS,
    MSM_MFS_INDEX_IMPORT_FAILED,
    MSM_MFS_INDEX_IMPORT_ABORTED
} MSM_MFS_INDEX_IMPORT_STATUS;

/**   @brief Gets state of import vfile

      @param[in] vfileHandle - handle of the import vfile
      @param[out] importState - current status of vfile index import from MFS DB

      @return #MFS_LOW_STATUS_OK on success,
      @return other error status when another error occurs.
*/
SYSTEM_STATUS  MFS_LOW_GetIndexImportStatus(MSM_MFS_VFILE_HANDLE vfileHandle, MSM_MFS_INDEX_IMPORT_STATUS *importStatus);

/**   @brief Sets a new import state for import vfile

      @param[in] vfileHandle - handle of the import vfile
      @param[in] importState - new status of index import to save in MFS DB

      @return #MFS_LOW_STATUS_OK on success,
      @return other error status when another error occurs.
*/
SYSTEM_STATUS  MFS_LOW_SetIndexImportStatus(MSM_MFS_VFILE_HANDLE vfileHandle, MSM_MFS_INDEX_IMPORT_STATUS importStatus);

/**   @brief Checks if two vfile handles points to the same vfile

    The function returns the boolean indicating if it is the same vfile

     @param[in] vfileHandle1 - first vfile handle
     @param[in] vfileHandle2 - second vfile handle
     @param[out] pIsSame - return value

     @return #MSM_MFS_STATUS_OK on success
     @return other error status in case of any error
*/
SYSTEM_STATUS  MFS_LOW_SRVS_IsSameVfile(MSM_MFS_VFILE_HANDLE  vfileHandle1,
                                        MSM_MFS_VFILE_HANDLE  vfileHandle2,
                                        bool *pIsSame);


/** @brief Gets acquisition status of BDL vfile

    @param[in] vfile_locator - locator of the BDL vfile
    @param[out] acquisitionStatus - current status of vfile acquisition

    @return #MFS_LOW_STATUS_OK on success,
    @return other error status when another error occurs.
*/
SYSTEM_STATUS  MFS_LOW_GetAcquisitionStatus(SYSTEMLOCATOR_Handle vfile_locator,
                                            MSM_MFS_ACQ_STATUS *acquisitionStatus);

/** @brief Sets acquisition status of BDL vfile

    @param[in] vfile_locator - locator of the BDL vfile
    @param[in] acquisitionStatus - new status of vfile acquisition

    @return #MFS_LOW_STATUS_OK on success,
    @return other error status when another error occurs.
*/
SYSTEM_STATUS  MFS_LOW_SetAcquisitionStatus(SYSTEMLOCATOR_Handle vfile_locator,
                                            MSM_MFS_ACQ_STATUS acquisitionStatus);




/**   @brief Gets the parent directory of the working/shrec/pfile directory.

      @param[in] vfileHandle  vfile handle
      @param[out] workingParentDir  Full path to the working parent directory.

      @retval #MSM_MFS_STATUS_OK on success
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MFS_LOW_GetWorkingParentDir(MSM_MFS_VFILE_HANDLE vfileHandle,
                                    MFS_LOW_FILE_PATH *workingParentDir);

/**   @brief Gets the root directory for recordings on the primary disk.

      @param[out] rootDir  Full path to the root directory for recordings.

      @retval #MSM_MFS_STATUS_OK on success
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MFS_LOW_GetRootDir(MFS_LOW_FILE_PATH *rootDir);

/**   @brief Gets the root directory for recordings on the specified disk.

      @param[in] diskHandle  disk handle
      @param[out] rootDir  Full path to the root directory for recordings.

      @retval #MSM_MFS_STATUS_OK on success
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MFS_LOW_GetRootDir_By_Disk(SYSTEMCOMMON_DEVICE_HANDLE diskHandle, MFS_LOW_FILE_PATH *rootDir);




/**   @brief Exports a shared vfile into buffer to be sent to remote client.
             The function must be called only for recorded vfiles.

      @param[in] vfile_locator  Locator of the vfile to export
      @param[out] buffer  The buffer with serialized data about the vfile.  The buffer is allocated, freed by call to MFS_LOW_ExportReleaseBuffer.
      @param[out] bufferLength  Length of the buffer.

      @retval #MSM_MFS_STATUS_OK on success
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MFS_LOW_ExportVfile(SYSTEMLOCATOR_Handle vfile_locator, uint8_t **buffer, uint32_t *bufferLength);


/**   @brief Release export buffer.

      @param[in] buffer  Free the exported buffer.
      @retval #MSM_MFS_STATUS_OK on success
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MFS_LOW_ExportReleaseBuffer(uint8_t **buffer);


/**   @brief Imports vfile into the database. The buffer must be obtained previously on server using MSM_MFS_ExportVfile

      @param[in] ref_locator  A Network Source Locator or some other locator to reference the imported vfile with.
                            The locator can be used as a replacement for the vfile locator in vfile_open() and vfile_delete() APIs.
                            If a vfile locator is required open the vfile with the reference locator and create one.
      @param[in] buffer  Buffer with serialized data about remote vfile
      @param[in] bufferLength  Length of the buffer
      @param[out] pVfile_handle   vfile handle for the created vfile.

      @retval #MSM_MFS_STATUS_OK on success
      @retval other error status when another error occurs.
*/
SYSTEM_STATUS MFS_LOW_ImportVfile(SYSTEMLOCATOR_Handle ref_locator, const uint8_t *buffer, uint32_t bufferLength, MSM_MFS_VFILE_HANDLE *pVfile_handle);


/**  @brief Reports starting of Smooth Streaming download process.

     @param[in] session_handle - session handle.

     @return #MSM_MFS_STATUS_OK on success
     @return #MSM_MFS_STATUS_INVALID_SESSION_HANDLE when the given session handle doesn't exist.
     @return other error status when another error occurs..
*/
SYSTEM_STATUS MFS_LOW_SmoothStreamingDownloadStarted(MFS_LOW_SESSION_HANDLE session_handle);

/**  @brief Reports stopping of Smooth Streaming download process.  This function updates
            shrec and vfile boundaries according to the size of downloaded stream file.

     @param[in] session_handle - session handle

     @return #MSM_MFS_STATUS_OK on success
     @return #MSM_MFS_STATUS_INVALID_SESSION_HANDLE when the given session handle doesn't exist.
     @return other error status when another error occurs.
*/
SYSTEM_STATUS MFS_LOW_SmoothStreamingDownloadStopped(MFS_LOW_SESSION_HANDLE session_handle);

/** @}
  * End of group belonging
  */


/** @}
  * End of group belonging
  */


#endif /* COMP_IF_H_ */

/* ICD RULE - must have final whitespace at end of header (and source files) */
