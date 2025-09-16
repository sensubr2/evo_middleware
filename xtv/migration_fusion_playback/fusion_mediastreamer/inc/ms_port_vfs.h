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

#ifndef _MS_PORT_VFS_H_
#define _MS_PORT_VFS_H_

/** @addtogroup MS_PORT_VFS_DESCRIPTION
 * The following is the high level description of the functionality of the MS_PORT_VFS module.
 *  @{
    The MS_PORT_VFS module is a porting layer to virtual file system. 
    Its main purpose is to access virtual files: open/close, get virtual boundaries, etc.
*/
/** @} 
 * End of group belonging
 */

/* system include files */

/* project include files */
#include "ms_types.h"
#include "xtvtypes.h"

/** @addtogroup MS_PORT_VFS_DATATYPES
 * The following typedefs and definitions belong to group MS_PORT_VFS
 *  @{
 */

/** @brief session handle 
 */
typedef XULONG MS_VFS_SESSION_HANDLE;

/** @brief the invalid value of a session handle 
 */
#define MS_VFS_SESSION_HANDLE_ILLEGAL (0xFFFFFFFF)

/** @brief the max size of file name 
 */
#define MS_VFS_MAX_PATH_SIZE 255

/** @brief return status 
 */
typedef enum _MS_PORT_VFS_STATUS
{
    E_MS_PORT_VFS_STATUS_INVALID = 0,

    E_MS_PORT_VFS_STATUS_SUCCESS,
    E_MS_PORT_VFS_STATUS_ERROR,
    E_MS_PORT_VFS_STATUS_EOF,
    E_MS_PORT_VFS_STATUS_BOF,
    E_MS_PORT_VFS_STATUS_INVALID_SESSION_HANDLE_ERROR,
    E_MS_PORT_VFS_STATUS_INVALID_ARGUMENT,
    E_MS_PORT_VFS_STATUS_ALREADY_OPEN,
				  
    E_MS_PORT_VFS_STATUS_LAST
} MS_PORT_VFS_STATUS;

/** @} 
 * End of group belonging
 */

/** @addtogroup MS_PORT_VFS_INTERFACE
 * The following component interface belongs to the MS_PORT_VFS group.
 *  @{
 */

/** 
 * @brief open a session to virtual FS.
 * 
 * @param p_file_name pointer to file name. might
 *        be virtual or physical file on the disk.    
 * @param p_session_handle the returned handle to session.
 * @param p_file_size the returned file size in VFS.
 * @param p_physical_filename the returned file name for xtvfs open.
 * 
 * @return 
 * 
 * @temporal synchronous, long 
 */
PUBFUNC MS_PORT_VFS_STATUS MS_PORT_VFS_OpenSession(
    _in_  const char            *p_file_name,
    _out_ MS_VFS_SESSION_HANDLE *p_session_handle,
    _out_ XI64                  *p_file_size,
    _out_ char                  *p_physical_file_name);

/** 
 * @brief Close a session to Virtual FS.
 * @pre Session should be opened.
 * 
 * @param vfs_session_handle handle to session to be closed. 
 * 
 * @return 
 * 
 * @temporal synchronous, immediate 
 * @sa MS_PORT_VFS_OpenSession
 */
PUBFUNC MS_PORT_VFS_STATUS MS_PORT_VFS_CloseSession(
    _in_ MS_VFS_SESSION_HANDLE session_handle);

/** 
 * @brief get vfile boundaries and lock them to prevent
 * sharing violations with other components.
 * @pre session should be opened
 * 
 * @param session_handle handle to vfs session
 * @param requested_start start boundary requested
 * @param requested_end end boundary requested
 * @param p_start_byte start boundary returned
 * @param p_end_byte end baundary returned
 * 
 * @return 
 * 
 * @temporal synchronous, immediate
 */
PUBFUNC MS_PORT_VFS_STATUS MS_PORT_VFS_GetAndLockBoundaries(
    _in_  MS_VFS_SESSION_HANDLE session_handle,
    _in_  XI64 requested_start,
    _in_  XI64 requested_end,
    _out_ XI64 *p_start_byte,
    _out_ XI64 *p_end_byte);

/** 
 * @brief notify vfs that the recording is ended.
 * @pre session must be opened
 * 
 * @param session_handle the handle to session
 * @param last_recorded_byte the last byte written to disk by the MS
 * 
 * @return 
 * 
 * @temporal synchronous, long 
 */
PUBFUNC MS_PORT_VFS_STATUS MS_PORT_VFS_ReportEndByte(
    _in_ MS_VFS_SESSION_HANDLE session_handle,
    _in_ XI64                  last_recorded_byte,
    _in_ XI64                  last_recorded_time);


/** 
 * @brief notify vfs that the segmented download is ended or started.
 * @pre session must be opened
 * 
 * @param session_handle the handle to session
 * @param last_recorded_byte the last byte written to disk by the MS
 * 
 * @return 
 * 
 * @temporal synchronous, long 
 */

PUBFUNC MS_PORT_VFS_STATUS MS_PORT_VFS_ReportSegmentedDownloadState(
    _in_ MS_VFS_SESSION_HANDLE session_handle,
    _in_ XBOOL                 is_start); 


/** 
 * @brief boolean function return whether the VFS support 
 *        last LCM padding. 
 * 
 * @param p_is_write_last returned result
 * 
 * @return 
 * 
 * @temporal synchronous, immediate
 */
PUBFUNC MS_PORT_VFS_STATUS MS_PORT_VFS_IsWriteLastQuantum(
    _out_ XBOOL *p_is_write_last);




/** 
 * @brief  Retrieve the sector size and alignment of the disk. 
 *         Implementation uses sector_size=aligment as there is no reason to use alignment smaller 
 *         then sector size as it will be more hard to handle and will result in not fully 
 *         using the buffers (as we might start at a point permitted by the alignment 
 *         but in the middle of the sector size. From the application POV they could be different. 
 *         (don't want to restrict the API). 
 *
 * @param p_required_alignment  output parameter , disk alignment . 
 * @param p_sector_size  output parameter, disk sector size. 
 * 
 * @return E_MS_PORT_VFS_STATUS_SUCCESS on success, E_MS_PORT_VFS_STATUS_ERROR else. 
 * 
 * @temporal synchronous, immediate 
 * @sa 
 */
PUBFUNC MS_PORT_VFS_STATUS MS_PORT_VFS_GetDiskProperties (
    _out_ XULONG *p_required_alignment,
    _out_ XULONG *p_sector_size);


/** 
 * @brief  returns the physical stream filename for the given "file name", which in FUSION is a locator
 *         (SHREC or VFILE), and in MOR the same name.
 *         
 *         
 *         
 *
 * @param p_file_name  in parameter, the filename to translate
 * @param p_physical_file_name  output parameter, the physical filename. must be an allocated buffer.
 * 
 * @return E_MS_PORT_VFS_STATUS_SUCCESS on success, E_MS_PORT_VFS_STATUS_ERROR else. 
 * 
 * @temporal synchronous, immediate 
 * @sa 
 */

PUBFUNC MS_PORT_VFS_STATUS MS_PORT_VFS_GetPhysicalStreamFileName( 
    _in_  const XCHAR* p_file_name,
    _out_ XCHAR*       p_physical_file_name); 

/** @} 
 * End of group belonging
 */

#endif  /* _MS_PORT_VFS_H_ */

