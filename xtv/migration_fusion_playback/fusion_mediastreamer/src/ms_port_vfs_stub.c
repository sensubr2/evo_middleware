/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details:
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author:  $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <string.h>

/* project include files */
#include "ms_xdebug.h"
#include "ms_types.h"
#include "ms_utils.hpp"

#include "ms_port_vfs.h"

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_PORT_VFS_STUB_FILE_ID, "MS_PORT_VFS");
#define MS_VFS_SESSION_HANDLE_DUMMY 0xFFFFFFFE

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC MS_PORT_VFS_STATUS MS_PORT_VFS_OpenSession(
    _in_  const char *p_file_name,
    _out_ MS_VFS_SESSION_HANDLE *p_session_handle,
    _out_ XI64 *p_file_size,
    _out_ char *p_physical_file_name)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_VFS_OpenSession");

    /* put dummy handle, in case the above layers checks this handle */
    *p_session_handle = MS_VFS_SESSION_HANDLE_DUMMY;

    /* return the physical file name as the given file name */
    strncpy(p_physical_file_name, p_file_name, MS_VFS_MAX_PATH_SIZE);
    /* make sure the name is valid string */
    p_physical_file_name[MS_VFS_MAX_PATH_SIZE-1] = '\0';

    /* return infinite size */
    XI64Set(p_file_size, &ms_max64);
    
    return E_MS_PORT_VFS_STATUS_SUCCESS;
}

/*===========================================================================*/
PUBFUNC MS_PORT_VFS_STATUS MS_PORT_VFS_CloseSession(
    _in_ MS_VFS_SESSION_HANDLE session_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_VFS_CloseSession");

    return E_MS_PORT_VFS_STATUS_SUCCESS;
}

/*===========================================================================*/
PUBFUNC MS_PORT_VFS_STATUS MS_PORT_VFS_GetAndLockBoundaries(
    _in_  MS_VFS_SESSION_HANDLE session_handle,
    _in_  XI64 requested_start,
    _in_  XI64 requested_end,
    _out_ XI64 *p_start_byte,
    _out_ XI64 *p_end_byte)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_VFS_GetAndLockBoundaries");
    
    /* return file boundary from 0 to infinite (0xFFFFFFFF),
       never return EOF/BOF */
    XI64Set(p_start_byte, &ms_zero64);
    XI64Set(p_end_byte, &ms_max64);

    return E_MS_PORT_VFS_STATUS_SUCCESS;
}

/*===========================================================================*/
PUBFUNC MS_PORT_VFS_STATUS MS_PORT_VFS_ReportEndByte(
    _in_ MS_VFS_SESSION_HANDLE session_handle,
    _in_ XI64 last_recorded_byte,
    _in_ XI64 last_recorded_time)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_VFS_ReportEndByte");

    return E_MS_PORT_VFS_STATUS_SUCCESS;
}


PUBFUNC MS_PORT_VFS_STATUS MS_PORT_VFS_ReportSegmentedDownloadState(
    _in_ MS_VFS_SESSION_HANDLE session_handle,
    _in_ XBOOL                 is_start)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_VFS_ReportSegmentedDownloadState");

    return E_MS_PORT_VFS_STATUS_SUCCESS;
}
/*===========================================================================*/
PUBFUNC MS_PORT_VFS_STATUS MS_PORT_VFS_IsWriteLastQuantum(
    _out_ XBOOL *p_is_write_last)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_VFS_IsWriteLastQuantum");
    
    *p_is_write_last = XFALSE;

    return E_MS_PORT_VFS_STATUS_SUCCESS;
}

PUBFUNC MS_PORT_VFS_STATUS MS_PORT_VFS_GetDiskProperties (
    _out_ XULONG *p_required_alignment,
    _out_ XULONG *p_sector_size)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_VFS_IsWriteLastQuantum");
    XDEBUG_TRACE1_0("within MS_PORT_VFS_GetSectorSize");
#ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
    *p_sector_size = DISK_SECTOR_SIZE_4K;
    *p_required_alignment = DISK_SECTOR_SIZE_4K;
    XDEBUG_TRACE1_0("return DISK_SECTOR_SIZE_4K");
#else
    *p_sector_size = DISK_SECTOR_SIZE_512;
    *p_required_alignment = DISK_SECTOR_SIZE_512;
    XDEBUG_TRACE1_0("return DISK_SECTOR_SIZE_511");
#endif
    return E_MS_PORT_VFS_STATUS_SUCCESS;
}

PUBFUNC MS_PORT_VFS_STATUS MS_PORT_VFS_GetPhysicalStreamFileName( 
    _in_  const XCHAR* p_file_name,
    _out_ XCHAR*       p_physical_file_name)
{
    
    strcpy((char*)p_physical_file_name, (const char*)p_file_name); 

    return E_MS_PORT_VFS_STATUS_SUCCESS; 
}
