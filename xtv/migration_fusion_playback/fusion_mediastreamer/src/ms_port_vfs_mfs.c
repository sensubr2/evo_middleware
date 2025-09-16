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

/* project include files */
#include "mfs_low.h"

#include "ms_xdebug.h"
#include "ms_types.h"
#include "ms_common.hpp"
#include "ms_utils.hpp"
#include "ms_port_vfs.h"
#include "fs_server.h"
#if defined(FUSION_MDI)
#include "meta_prp.h"
#include "meta_rpl.h"
#endif
#include <string.h> /* for strncpy*/

#include "pdm_devices.h" /* WP345 aka 4K */

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_PORT_VFS_FILE_ID, "MS_PORT_VFS");


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Private methods
\*****************************************************************************/
PRVFUNC MS_PORT_VFS_STATUS HandleShrecVfileOpenSession(
    _in_  const char *p_file_name,
    _out_ MS_VFS_SESSION_HANDLE *p_session_handle,
    _out_ XI64 *p_end_byte,
    _out_ char *p_physical_file_name);

PRVFUNC MS_PORT_VFS_STATUS GetEndByte(
    _in_  MS_VFS_SESSION_HANDLE session_handle,
    _in_  MFS_LOW_SESSION_TYPE  session_type,
    _out_ XI64 *p_end_byte);

PRVFUNC void ConvertMfsStatusToMsVfsStatus(
    _in_  SYSTEM_STATUS      mfs_status,
    _out_ MS_PORT_VFS_STATUS *ms_vfs_status);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC MS_PORT_VFS_STATUS MS_PORT_VFS_OpenSession(
    _in_  const char            *p_file_name,
    _out_ MS_VFS_SESSION_HANDLE *p_session_handle,
    _out_ XI64                  *p_file_size,
    _out_ char                  *p_physical_file_name)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_VFS_OpenSession");

    SYSTEM_STATUS           mfs_status  = MSM_MFS_STATUS_OK;
    MS_PORT_VFS_STATUS      ms_status = E_MS_PORT_VFS_STATUS_SUCCESS;
    MFS_LOW_FILE_TYPE       file_type;
    const char *file_name;

    *p_session_handle = MS_VFS_SESSION_HANDLE_ILLEGAL;

    /* in the case of BDL in fusion we will have the full path and the file name, MFS doesn't expect that
      the path will be here he expects only the file name so we delete the path and give him only the file name*/

	file_name  = strrchr(p_file_name,(char)MS_PATH_SEPARATOR);

	if (file_name == NULL)
	{
		file_name = p_file_name;
	}else
	{
		file_name++;
	}

    /* Retrieving the (MFS) file type of the supplied file */
    mfs_status = MFS_LOW_SRVS_CheckName((XCHAR *)file_name, &file_type);

    ConvertMfsStatusToMsVfsStatus(mfs_status, &ms_status);

    if (ms_status != E_MS_PORT_VFS_STATUS_SUCCESS)
    {
	MS_ASSERT_ZERO("failed to get MFS file type");
    }
    else
    {
	XDEBUG_TRACE2_2("MFS_LOW_SRVS_CheckName() for file: %s"
			"returned file_type = %d\n",
			file_name,
			file_type);

	switch(file_type)
	{
	    case MFS_LOW_FILE_TYPE_SHREC:
	    case MFS_LOW_FILE_TYPE_VFILE:
		ms_status = HandleShrecVfileOpenSession(file_name,
							p_session_handle,
							p_file_size,
							p_physical_file_name);

		MS_ASSERT(ms_status == E_MS_PORT_VFS_STATUS_SUCCESS);
		break;

	    case MFS_LOW_FILE_TYPE_DATA:
		XDEBUG_WARN1_1("open session was called with data file type"
			       "for file %s. Session was not opened!!",
			       file_name);

		/* return the physical file name as the given file name */
		strncpy((char *)p_physical_file_name,
			(char *)file_name,
			MS_VFS_MAX_PATH_SIZE);
		/* make sure the name is valid string */
		p_physical_file_name[MS_VFS_MAX_PATH_SIZE-1] = '\0';

		ms_status = E_MS_PORT_VFS_STATUS_SUCCESS;
		break;

	    default:
		/* The returned file_type is not valid */
		MS_ASSERT_ZERO("MFSLO_Check_Name() returned an invalid file type");

		/* make sure the name is valid string */
		p_physical_file_name[0] = '\0';

		ms_status = E_MS_PORT_VFS_STATUS_INVALID_ARGUMENT;
		break;
	}
    }

    return ms_status;
}

/*===========================================================================*/
PUBFUNC MS_PORT_VFS_STATUS MS_PORT_VFS_CloseSession(
    _in_ MS_VFS_SESSION_HANDLE session_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_VFS_CloseSession");

    SYSTEM_STATUS           mfs_status  = MSM_MFS_STATUS_OK;
    MS_PORT_VFS_STATUS      ms_status = E_MS_PORT_VFS_STATUS_SUCCESS;

    if (session_handle != MS_VFS_SESSION_HANDLE_ILLEGAL)
    {
        mfs_status = MFS_LOW_MGMT_CloseSession(
	    (MFS_LOW_SESSION_HANDLE)session_handle,
	    MFS_LOW_CLIENT_ID_MS);

	ConvertMfsStatusToMsVfsStatus(mfs_status, &ms_status);
	MS_ASSERT(ms_status == E_MS_PORT_VFS_STATUS_SUCCESS);
    }
    else
    {
	/* TODO: if session handle is illegal, we may have a data file that
	   should not return error. */
	MS_ASSERT_ZERO("Illegal session handle. Did we get to data files ?!");
 	ms_status = E_MS_PORT_VFS_STATUS_INVALID_SESSION_HANDLE_ERROR;
    }

    return ms_status;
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

    SYSTEM_STATUS           mfs_status  = MSM_MFS_STATUS_OK;
    MS_PORT_VFS_STATUS      ms_status   = E_MS_PORT_VFS_STATUS_SUCCESS;
    MFS_LOW_REQUEST_STATUS  request_status = MFS_LOW_REQUEST_STATUS_INVALID;
    XI64                    reserved_range_start; /* range reserved by MFS */
    XI64                    reserved_range_end;   /* range reserved by MFS */

    /*
      check that the handle given is legal.
      TODO: check also the type of this handle, since this
      function can be called only for V Files!!!
    */
    if (session_handle != MS_VFS_SESSION_HANDLE_ILLEGAL)
    {
	/*
	   Request to use range from MFS:
	   Need to lock the range in MFS before using it, to
	   prevent deletion of this range by another component.

	   Reserved boundaries: The boundaries returned by MFS,
	   according to the boundaries that were requested.

	   p_start_byte, p_end_byte: the boundaries of the vfile.
	*/
	mfs_status = MFS_LOW_SRVS_Request_To_Use_Range(
	    (MFS_LOW_SESSION_HANDLE)session_handle,
	    requested_start,
	    requested_end,
	    &request_status,
	    &reserved_range_start,
	    &reserved_range_end,
	    p_start_byte,
	    p_end_byte);

	XDEBUG_TRACE2_4("Request MFS range: requested([%d, %d]:[%d, %d]), ",
			XI64Hi(&requested_start),
			XI64Low(&requested_start),
			XI64Hi(&requested_end),
			 XI64Low(&requested_end));

	XDEBUG_TRACE2_6("boundaries([%d, %d]:[%d, %d]), "
			"request stat=%d, mfs stat=%d.",
			XI64Hi(p_start_byte),
			XI64Low(p_start_byte),
			XI64Hi(p_end_byte),
			XI64Low(p_end_byte),
			request_status,
			mfs_status);

	ConvertMfsStatusToMsVfsStatus(mfs_status, &ms_status);

	if (ms_status == E_MS_PORT_VFS_STATUS_SUCCESS)
	{
	    /* Handle EOF status:
	       convert the request status to ms_status */
	    switch(request_status)
	    {
		case MFS_LOW_REQUEST_STATUS_BOF:
		    ms_status = E_MS_PORT_VFS_STATUS_BOF;
		    break;
		case MFS_LOW_REQUEST_STATUS_EOF:
		    ms_status = E_MS_PORT_VFS_STATUS_EOF;
		    break;
		case MFS_LOW_REQUEST_STATUS_INVALID:
		case MFS_LOW_REQUEST_STATUS_LAST:
		    /* If didn't get to BOF or EOF, not sure what the
		       MFS will return... */
		    break;
	    }

	    /* if EOF is -1, means that the record is on going,
	       since there is no end, set infinite EOF
	       (make the calculations simpler to the higher levels)

	       TODO: not sure that the MFS really returns -1... It might
	       return 0xFFFF as needed, and the documentation is refering to
	       it as -1. need to check..., any case - fix the eof as we want it.
	    */
	    if (XI64Equal(p_end_byte, &ms_minus_one64))
	    {
		XI64Set(p_end_byte, &ms_max64);
	    }

	    /*
	       check the boundaries that were returned:
	       vfile end < vfile start or
	       vfile start < 0
	       are errors in the MFS!
	    */
	    if (!XI64GE(p_end_byte, p_start_byte) ||
		 (!XI64GE(p_start_byte, &ms_zero64)))
	    {
		ms_status = E_MS_PORT_VFS_STATUS_ERROR;
		MS_ASSERT_ZERO("Got invalid file boundaries from MFS: vfile end is "
			      "grater than vfile start, or vfile start is illegal");
	    }
	}
	else /* failed to request baundaries */
	{
	    MS_ASSERT_ZERO("Failed to get boundaries by MFS_LOW_SRVS_Request_To_Use_Range. "
			  "Verify that the file is a V File and not Shrec or Data file !");
	}
    }
    else /* illegal session handle */
    {
	/* TODO: handle data file types */
	ms_status = E_MS_PORT_VFS_STATUS_INVALID_SESSION_HANDLE_ERROR;
	MS_ASSERT_ZERO("Illegal session handle");
    }

    return ms_status;
}

/*===========================================================================*/
PUBFUNC MS_PORT_VFS_STATUS MS_PORT_VFS_ReportEndByte(
    _in_ MS_VFS_SESSION_HANDLE session_handle,
    _in_ XI64 last_recorded_byte,
    _in_ XI64 last_recorded_time)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_VFS_ReportEndByte");

    SYSTEM_STATUS           mfs_status  = MSM_MFS_STATUS_OK;
    MS_PORT_VFS_STATUS      ms_status   = E_MS_PORT_VFS_STATUS_SUCCESS;

    XDEBUG_TRACE1_5("session=%d, ms_end=[%d, %d], last time=[%d, %d]",
		    session_handle,
		    XI64Hi(&last_recorded_byte),
		    XI64Low(&last_recorded_byte),
		    XI64Hi(&last_recorded_time),
		    XI64Low(&last_recorded_time));

    if (session_handle != MS_VFS_SESSION_HANDLE_ILLEGAL)
    {
	mfs_status = MFS_LOW_MGMT_Report_End(session_handle,
					     last_recorded_byte,
					     last_recorded_time);

	ConvertMfsStatusToMsVfsStatus(mfs_status, &ms_status);

	MS_ASSERT(ms_status == E_MS_PORT_VFS_STATUS_SUCCESS);
    }
    else /* session handle is illegal */
    {
	ms_status = E_MS_PORT_VFS_STATUS_INVALID_SESSION_HANDLE_ERROR;
	MS_ASSERT_ZERO("Illegal session handle");
    }

    return ms_status;
}

/*===========================================================================*/
PUBFUNC MS_PORT_VFS_STATUS MS_PORT_VFS_ReportSegmentedDownloadState(
    _in_ MS_VFS_SESSION_HANDLE session_handle,
    _in_ XBOOL                 is_start)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_VFS_ReportSegmentedDownloadState");

    SYSTEM_STATUS           mfs_status  = MSM_MFS_STATUS_OK;
    MS_PORT_VFS_STATUS      ms_status   = E_MS_PORT_VFS_STATUS_SUCCESS;

    XDEBUG_TRACE1_2("session=%d, is_start=%d", session_handle, is_start);

    if (session_handle != MS_VFS_SESSION_HANDLE_ILLEGAL)
    {

	if (XTRUE == is_start)
	{
	    mfs_status = MFS_LOW_SmoothStreamingDownloadStarted(session_handle);
	}
	else
	{
	    mfs_status = MFS_LOW_SmoothStreamingDownloadStopped(session_handle);
	}

	ConvertMfsStatusToMsVfsStatus(mfs_status, &ms_status);

	MS_ASSERT(ms_status == E_MS_PORT_VFS_STATUS_SUCCESS);
    }
    else /* session handle is illegal */
    {
	ms_status = E_MS_PORT_VFS_STATUS_INVALID_SESSION_HANDLE_ERROR;
	MS_ASSERT_ZERO("Illegal session handle");
    }
    return ms_status ;
}

/*===========================================================================*/
PUBFUNC MS_PORT_VFS_STATUS MS_PORT_VFS_IsWriteLastQuantum(
    _out_ XBOOL *p_is_write_last)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_VFS_IsWriteLastQuantum");

    XDEBUG_TRACE3_0("In");

    *p_is_write_last = XTRUE;

    return E_MS_PORT_VFS_STATUS_SUCCESS;
}

/*****************************************************************************\
  \Private Functions bodies
\*****************************************************************************/

/**
 * @brief handle open session for shrecs and vfiles
 * @pre the file type is shrec or vfile
 *
 * @param p_file_name name of the shrec/vfile
 * @param p_session_handle returned session handle
 * @param p_physical_file_name returned physical name
 *
 * @return
 *
 * @temporal synchronous, immediate
 */
PRVFUNC MS_PORT_VFS_STATUS HandleShrecVfileOpenSession(
    _in_  const char *p_file_name,
    _out_ MS_VFS_SESSION_HANDLE *p_session_handle,
    _out_ XI64 *p_end_byte,
    _out_ char *p_physical_file_name)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleShrecVfileOpenSession");

    SYSTEM_STATUS           mfs_status  = MSM_MFS_STATUS_OK;
    MS_PORT_VFS_STATUS      ms_status = E_MS_PORT_VFS_STATUS_SUCCESS;
    MFS_LOW_SESSION_HANDLE  mfs_handle = MFS_LOW_SESSION_HANDLE_ILLEGAL;
    MFS_LOW_SESSION_TYPE    session_type;

    /* File is either a Shrec or a Vfile - open a mfs session */
    mfs_status = MFS_LOW_MGMT_OpenSession((XCHAR *)p_file_name,
					  MFS_LOW_CLIENT_ID_MS,
					  &session_type,
					  &mfs_handle);

    ConvertMfsStatusToMsVfsStatus(mfs_status, &ms_status);

    if ((ms_status == E_MS_PORT_VFS_STATUS_SUCCESS) &&
	(MFS_LOW_SESSION_HANDLE_ILLEGAL == mfs_handle))
    {
	ms_status = E_MS_PORT_VFS_STATUS_INVALID_SESSION_HANDLE_ERROR;
    }

    XDEBUG_TRACE1_4("MFS_LOW_MGMT_OpenSession() mfs_status=%d, "
		    "mfs_handle=%d, session_type=%d, for file: %s.",
		    mfs_status,
		    mfs_handle,
		    session_type,
		    p_file_name);

    MS_XERR_AB(ms_status == E_MS_PORT_VFS_STATUS_SUCCESS);

    /* From now on, we need to call MFSLO_CloseSession()
       in case of an error encountered in this function. */
    *p_session_handle = (MS_VFS_SESSION_HANDLE)mfs_handle;

    /* if the session type is SHREC file, get the file
       end byte from MFS, otherwise put infinite */
    ms_status = GetEndByte(
	mfs_handle,
	session_type,
	p_end_byte);

    MS_XERR_AB(ms_status == E_MS_PORT_VFS_STATUS_SUCCESS);

    /* get the physical file name for this session
       required for XTVFS open */
    mfs_status =
	MFS_LOW_SRVS_GetPFile_StreamFile_ByHandle(
	    mfs_handle,
	    (XCHAR *)p_physical_file_name);

    ConvertMfsStatusToMsVfsStatus(mfs_status, &ms_status);
    XDEBUG_TRACE1_2("MFSLO_GetPFile_StreamFile_ByHandle(): "
		    "(mfs_status = %d) for file: %s.",
		    mfs_status,
		    p_file_name);
    MS_XERR_AB(ms_status == E_MS_PORT_VFS_STATUS_SUCCESS);

    /* Assuring that the File Name which was returned by MFS is a string */
    p_physical_file_name[MFS_LOW_MAX_PATH_SIZE-1] = '\0';

    XDEBUG_TRACE1_3("MFSLO_GetPFile_StreamFile_ByHandle() for file: %s "
		    "returned FileName = %s, status=%d.",
		    p_file_name,
		    p_physical_file_name,
		    ms_status);

XDEBUG_EXIT_POINT:
    if (ms_status != E_MS_PORT_VFS_STATUS_SUCCESS)
    {
	/* if the session handle was opened, close it
	   if the close failed, don't override the error code */
	if (mfs_handle != MFS_LOW_SESSION_HANDLE_ILLEGAL)
	{
	    mfs_status = MFS_LOW_MGMT_CloseSession(mfs_handle,
						   MFS_LOW_CLIENT_ID_MS);
	}

	/* update the output params to be invalid */
	*p_session_handle = MFS_LOW_SESSION_HANDLE_ILLEGAL;

        /* if the open file failed, put infinite file size */
	XI64Set(p_end_byte, &ms_max64);

        /* make sure that the file name is not garbaged */
	p_physical_file_name[0] = '\0';
    }

    return ms_status;

}

/**
 * @brief Get the end recorded byte from MFS for record type sessions
 * @pre session handle is opened, session type os record
 *
 * @param session_handle the handle to MFS session
 * @param session_type the type of the session as given at open
 * @param p_end_byte the returned end byte
 *
 * @return
 *
 * @temporal synchronous, immediate
 */
PRVFUNC MS_PORT_VFS_STATUS GetEndByte(
    _in_  MS_VFS_SESSION_HANDLE session_handle,
    _in_  MFS_LOW_SESSION_TYPE  session_type,
    _out_ XI64 *p_end_byte)
{
    XDEBUG_DEFINE_FUNC_INFO("GetEndByte");

    SYSTEM_STATUS           mfs_status  = MSM_MFS_STATUS_OK;
    MS_PORT_VFS_STATUS      ms_status   = E_MS_PORT_VFS_STATUS_SUCCESS;

    switch (session_type)
    {
	case MFS_LOW_SESSION_TYPE_RECORDING:
	    if (session_handle == MS_VFS_SESSION_HANDLE_ILLEGAL)
	    {
		ms_status = E_MS_PORT_VFS_STATUS_INVALID_SESSION_HANDLE_ERROR;
		MS_XERR_AB(session_handle == MS_VFS_SESSION_HANDLE_ILLEGAL);
	    }

	    mfs_status = MFS_LOW_SRVS_GetEndContentBySession(
		session_handle,
		p_end_byte);

	    ConvertMfsStatusToMsVfsStatus(mfs_status, &ms_status);
	    XDEBUG_TRACE1_5("MFS session=%d, file_size=[%d, %d], "
			    "mfs_stat=%d, ms stat=%d",
			    session_handle,
			    XI64Hi(p_end_byte),
			    XI64Low(p_end_byte),
			    mfs_status,
			    ms_status);
	    MS_XERR_AB(ms_status == E_MS_PORT_VFS_STATUS_SUCCESS);

	    /* handle cases were EOF is not updated in MFS and -1 is returned */
	    if (XI64Equal(p_end_byte, &ms_minus_one64))
	    {
		/* since this API is being called only at start of appended record,
		   The MFS should have update its end byte in the previous stop record.
		   So If we got -1, it is probably an error */
		XDEBUG_WARN2_0("End byte from MFS is -1. Not updated!");

		XI64Set(p_end_byte, &ms_max64);
	    }
	    break;

	case MFS_LOW_SESSION_TYPE_PLAYBACK:
	    /* playback type is not supported for end byte in MFS.
	       For MS use in playback, return a success and
	       put end byte infinite */
	    XDEBUG_TRACE2_0("Session type playback is not supported");

	    XI64Set(p_end_byte, &ms_max64);
	    ms_status = E_MS_PORT_VFS_STATUS_SUCCESS;

	    break;
	case MFS_LOW_SESSION_TYPE_INVALID:
	case MFS_LOW_SESSION_TYPE_LAST:
	    ms_status = E_MS_PORT_VFS_STATUS_INVALID_ARGUMENT;
	    MS_ASSERT_ZERO("Illegal session type");
	    break;
    }

XDEBUG_EXIT_POINT:
    if(ms_status != E_MS_PORT_VFS_STATUS_SUCCESS)
    {
	ms_status = E_MS_PORT_VFS_STATUS_INVALID_SESSION_HANDLE_ERROR;
	XI64Set(p_end_byte, &ms_max64);
    }

    return ms_status;
}

/* Note : The below implemnetation is only till we'll have PDM API to retrieve the sector size.
          Until then, we'll use the 'old' method to retrieve the information. */

PUBFUNC MS_PORT_VFS_STATUS MS_PORT_VFS_GetDiskProperties (
    _out_ XULONG *p_required_alignment,
    _out_ XULONG *p_sector_size)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_VFS_GetDiskProperties");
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


#if 0
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_VFS_GetDiskProperties");
    MS_PORT_VFS_STATUS 	 vfs_stat;
    PDM_DEVICES_SectorSize size;

    if (SYSTEM_STATUS_IS_OK(PDM_DEVICES_GetSupportedPhysicalSectorSize(&size)))
    {

	switch(size) {
	    case PDM_DEVICES_SectorSize512:
		*p_sector_size = 512;
		break;
	    case PDM_DEVICES_SectorSize4K:
		*p_sector_size = 4096;
		break;
	    default:
		XDEBUG_ERR1_1("PDM_DEVICES_GetSupportedPhysicalSectorSize wrong size tag %d\n", size);
		return E_MS_PORT_VFS_STATUS_ERROR;
		break;
	}
	*p_required_alignment = *p_sector_size;
	XDEBUG_TRACE1_2("Alignment AND sector size set by PDM = %d, sector_size = %d",
			*p_required_alignment, *p_sector_size);
	vfs_stat = E_MS_PORT_VFS_STATUS_SUCCESS;
    }
    else
    {
	XDEBUG_ERR1_0("PDM_DEVICES_GetSupportedPhysicalSectorSize failed\n");
	vfs_stat =  E_MS_PORT_VFS_STATUS_ERROR;
    }
    return vfs_stat;
#endif
}

/**
 * @brief convert mfs error code to ms internal error code
 *
 * @param mfs_status given mfs error code
 * @param ms_vfs_status returned ms error
 *
 * @temporal synchronous, immediate
 */
PRVFUNC void ConvertMfsStatusToMsVfsStatus(
    _in_  SYSTEM_STATUS      mfs_status,
    _out_ MS_PORT_VFS_STATUS *ms_vfs_status)
{
    XDEBUG_DEFINE_FUNC_INFO("ConvertMfsStatusToMsVfsStatus");

    switch(mfs_status)
    {
	case MSM_MFS_STATUS_OK:
	    *ms_vfs_status = E_MS_PORT_VFS_STATUS_SUCCESS;
	    return;
	case MSM_MFS_STATUS_ERROR:
	    *ms_vfs_status = E_MS_PORT_VFS_STATUS_ERROR;
	    return;
	case MSM_MFS_STATUS_MAX_SESSION_REACHED:
	    *ms_vfs_status = E_MS_PORT_VFS_STATUS_ERROR;
	    return;
	case MSM_MFS_STATUS_INVALID_SESSION_HANDLE:
	    *ms_vfs_status = E_MS_PORT_VFS_STATUS_INVALID_SESSION_HANDLE_ERROR;
	    return;
	case MSM_MFS_STATUS_INVALID_CLIENT_ID:
	    *ms_vfs_status = E_MS_PORT_VFS_STATUS_INVALID_ARGUMENT;
	    return;
	case MSM_MFS_STATUS_INVALID_NAME:
	    *ms_vfs_status = E_MS_PORT_VFS_STATUS_INVALID_ARGUMENT;
	    return;
	case MSM_MFS_STATUS_ALREADY_OPEN:
	    *ms_vfs_status = E_MS_PORT_VFS_STATUS_ALREADY_OPEN;
	    return;
    }

    MS_ASSERT_ZERO("Unknown MFS error code");

    return;
}

PUBFUNC MS_PORT_VFS_STATUS MS_PORT_VFS_GetPhysicalStreamFileName(
    _in_  const XCHAR *p_file_name,
    _out_ XCHAR       *p_physical_file_name)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_PORT_VFS_GetPhysicalStreamFileName");
    SYSTEM_STATUS      sys_stat;
    MS_PORT_VFS_STATUS vfs_status = E_MS_PORT_VFS_STATUS_ERROR;

    sys_stat = MFS_LOW_SRVS_GetPFile_StreamFile_ByName(
	(XCHAR *)p_file_name,
	(XCHAR *)p_physical_file_name);

    XERR_GO(SYSTEM_STATUS_IS_OK (sys_stat));


    vfs_status = E_MS_PORT_VFS_STATUS_SUCCESS;
XDEBUG_EXIT_POINT:
    return vfs_status;
}
