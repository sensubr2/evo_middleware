/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Handeling disk related API's

  ===========================================================================
  VSS file:    $Workfile: PvP_disk.c $    $Revision: 14 $
  VSS last change:    $Author: Rnimrod $    $Date: 8/30/04 1:09p $    $Modtime: 8/29/04 1:35p $

\*****************************************************************************/

/*****************************************************************************\
	Notes:


		This file is an extenstion to the PANEL that deals with File System access.

		Please note that the semaphre is NOT acquired for these functions (as no panel globals
		are accessed). If panel globals are needed to be accessed please consider using
		the semaphore.

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "pvp_common.h"
#include "pvp_gen.h"
#if (defined XTVSER_FEATURE_PDL) || (defined XTVSER_FEATURE_BDL)
#include "pvr_meta_utils.h"
#endif
#include "pvr_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
#include "sam.h"

#define REC_PMT_FILE_NAME "rec.pmt"
#define REC_TS_FILE_NAME "rec.ts"
#define REC_NAV_FILE_NAME "rec.nav"
#define FILE_FULL_PATH_LENGTH (256)
#define XDB_SAM_CLIENT_ID    (9)
#endif /* XTVSER_ENABLE_ANDROID_PLATFORM */

XDEBUG_DEFINE_FILE("PVP_DISK", PVR)

#ifndef UNUSED_ARG
#define UNUSED_ARG(a) {(void)(a);}
#endif

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* Constant to cut and save before the end of the file */
/* This to patch a MDI/FS bug */
#define CUT_AND_SAVE_GUARD_OFFSET (5* MILI_PER_SEC)


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC XSTATUS PvpDisk_PowerONForFile(_in_  XUCHAR* file_name);
PRVFUNC XSTATUS PvpDisk_PowerOFFForFile(_in_  XUCHAR* file_name);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*===========================================================================*/
XSTATUS PANEL_GetFileDuration  (_in_  XUCHAR* file_name ,
								_out_ XDURATION *pDuration)
{
	XDEBUG_DEFINE_FUNC("PANEL_GetFileDuration")

	XSTATUS status = X_OK;
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
	XLOCATOR_FILE file_locator;
	XCDATA        xcdata_file_name;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	XDEBUG_HIGH_REPORT_1(0u,"API call file_name(%s)",file_name);

	xcdata_file_name.data = file_name;
	xcdata_file_name.length = strlen((char *)file_name);

	XDEBUG_EXTBEFORE_3(0u, "XMW_LOCATOR_FILE_Make. file_name_length:%u, file_name:%s, file_open_type:%u",
		xcdata_file_name.length, xcdata_file_name.data, XFILE_OPEN_MODE_LINEAR_APPEND);

    status = XMW_LOCATOR_FILE_Make(	&xcdata_file_name,
								  XFILE_OPEN_MODE_LINEAR_APPEND,
									&file_locator);

	TYPE2STR_EAPI_XLOCATOR_FILE(&file_locator, src_str);
	XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_FILE_Make. status:%d, xlocator:%s", status, src_str);

	PvpDisk_PowerONForFile(file_name);
	if (XDEBUG_CHECK1(status == X_OK))
	{
		TYPE2STR_EAPI_XLOCATOR_FILE(&file_locator, src_str);
		XDEBUG_EXTBEFORE_1(0u, "XMW_PROGRAM_GetDuration. file_loc:%s", src_str);

	    status = XMW_PROGRAM_GetDuration((XLOCATOR_FILE *) &file_locator,pDuration);

		XDEBUG_EXTAFTER_2(0u, "XMW_PROGRAM_GetDuration. status:%d, duration:%d", status, *pDuration);
	}

	if (status != X_OK)
	{
		*pDuration = 0;

		/* Sara requested that the PANEL this hide error from the PSC */
		status = X_OK;
	}

	XDEBUG_HIGH_REPORT_2(0u,"API ret duration(%d) status(%d)", *pDuration , status);

	PvpDisk_PowerOFFForFile(file_name);
#else
    XCHAR TsName[FILE_FULL_PATH_LENGTH] = { '\0' };
    XCHAR NavName[FILE_FULL_PATH_LENGTH] = { '\0' };
    uint64_t offset = 0;
    SAMXTVFSFileStatus fileStat = { 0 };

    sprintf(TsName, "%s/%s", file_name, REC_TS_FILE_NAME);
    sprintf(NavName, "%s/%s", file_name, REC_NAV_FILE_NAME);

    if ( SAM_OK == SAM_Stat(XDB_SAM_CLIENT_ID, file_name, &fileStat))
    {
        status = get_stats_from_previous_recording(TsName, NavName, &offset, pDuration);
    }
#endif
	return status;

}
#if defined(XTVSER_FEATURE_PDL) || defined(XTVSER_FEATURE_BDL)
/*===========================================================================*/
XSTATUS PANEL_GetFileDurationEx  (_in_  XUCHAR* file_name ,
								_out_ XDURATION *pDuration)
{
	XDEBUG_DEFINE_FUNC("PANEL_GetFileDurationEx")
	XSTATUS status = X_OK;
	XLOCATOR_FILE file_locator;
	XCDATA        xcdata_file_name;
  	XULONG  file_size_kb;
  	META_SESSION  meta_session = META_SESSION_INVALID;
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	XDEBUG_HIGH_REPORT_1(0u,"API call file_name(%s)",file_name);


	xcdata_file_name.data = file_name;
	xcdata_file_name.length = strlen((char *)file_name);

	XDEBUG_EXTBEFORE_3(0u, "XMW_LOCATOR_FILE_Make. file_name_length:%u, file_name:%s, file_open_type:%u",
		xcdata_file_name.length, xcdata_file_name.data, XFILE_OPEN_MODE_LINEAR_APPEND);

  	status = XMW_LOCATOR_FILE_Make(	&xcdata_file_name,
								  XFILE_OPEN_MODE_LINEAR_APPEND,
									&file_locator);
	
	TYPE2STR_EAPI_XLOCATOR_FILE(&file_locator, src_str);
	XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_FILE_Make. status:%d, xlocator:%s", status, src_str);
	
	PvpDisk_PowerONForFile(file_name);
	if (XDEBUG_CHECK1(status == X_OK))
	{
		TYPE2STR_EAPI_XLOCATOR_FILE(&file_locator, src_str);
		XDEBUG_EXTBEFORE_1(0u, "XMW_PROGRAM_GetSize. file_loc:%s", src_str);

	    status = XMW_PROGRAM_GetSize(&file_locator,&file_size_kb);

		XDEBUG_EXTAFTER_2(0u, "XMW_PROGRAM_GetSize. status:%d, size in kb:%u", status, file_size_kb);
  	}

	if (XDEBUG_CHECK1(status == X_OK))
	{
	    status = PVR_META_OpenMetaSession(file_name, &meta_session);
  	}

	if (XDEBUG_CHECK1(status == X_OK))
	{
	    status = PVR_META_KBytes2Time(meta_session, file_size_kb, pDuration);
  }

	if (status != X_OK)
	{
		*pDuration = 0;

		/* Sara requested that the PANEL this hide error from the PSC */
		status = X_OK;
	}

	if ( meta_session != META_SESSION_INVALID)
		PVR_META_CloseMetaSession(meta_session);

	XDEBUG_HIGH_REPORT_3(0u,"API ret size (%d) duration(%d) status(%d)", file_size_kb, *pDuration , status);

	PvpDisk_PowerOFFForFile(file_name);
#else
    XCHAR TsName[FILE_FULL_PATH_LENGTH] = { '\0' };
    XCHAR NavName[FILE_FULL_PATH_LENGTH] = { '\0' };
    uint64_t offset = 0;
    SAMXTVFSFileStatus fileStat = { 0 };

    sprintf(TsName, "%s/%s", file_name, REC_TS_FILE_NAME);
    sprintf(NavName, "%s/%s", file_name, REC_NAV_FILE_NAME);

    if ( SAM_OK == SAM_Stat(XDB_SAM_CLIENT_ID, file_name, &fileStat))
    {
        status = get_stats_from_previous_recording(TsName, NavName, &offset, pDuration);
    }
#endif

	return status;

}
#endif
/*===========================================================================*/
XSTATUS PANEL_CutFile  (_in_  XUCHAR* file_name ,
						_in_  XPOSITION_OFFSET offset_type,
						_in_  XDURATION duration,
						_out_ XDURATION * pReal_cut_position)
{
	XDEBUG_DEFINE_FUNC("PANEL_CutFile")

	XSTATUS status=X_OK;
	XLOCATOR_FILE file_locator;
	XCDATA        xcdata_file_name;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	XDEBUG_HIGH_REPORT_3(0u,"API call file_name(%s) offset_type(%d) duation(%d)",
		file_name, offset_type, duration);


	xcdata_file_name.data = file_name;
	xcdata_file_name.length = strlen((char *)file_name);

	XDEBUG_EXTBEFORE_3(0u, "XMW_LOCATOR_FILE_Make. file_name_length:%u, file_name:%s, file_open_type:%u",
		xcdata_file_name.length, xcdata_file_name.data, XFILE_OPEN_MODE_LINEAR_APPEND);

    status = XMW_LOCATOR_FILE_Make(	&xcdata_file_name,
		XFILE_OPEN_MODE_LINEAR_APPEND,
									&file_locator);

	TYPE2STR_EAPI_XLOCATOR_FILE(&file_locator, src_str);
	XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_FILE_Make. status:%d, xlocator:%s", status, src_str);

	PvpDisk_PowerONForFile(file_name);
	if (XDEBUG_CHECK1(status == X_OK))
	{
		TYPE2STR_EAPI_XLOCATOR_FILE(&file_locator, src_str);
		XDEBUG_EXTBEFORE_3(0u, "XMW_PROGRAM_Cut. file_loc:%s, offset_type:%d, cut_point:%d", 
			src_str, offset_type, duration);

		status = XMW_PROGRAM_Cut(&file_locator,
			offset_type,
			duration,
			pReal_cut_position);

		XDEBUG_EXTAFTER_2(0u, "XMW_PROGRAM_Cut. status:%d, real cut point:%d", status, *pReal_cut_position);
	}

	if (status != X_OK)
	{
		*pReal_cut_position = 0;
	}

	//XDEBUG_HIGH_REPORT_2(0u,"API ret real_cut_pos(%d) status(%d)", *pReal_cut_position, status);
	XDEBUG_MILESTONE_5( 0u, "panel cut file file_name(%s) offset_type(%d) duation(%d), real_cut_pos(%d), stat(%d)",
		file_name, offset_type, duration, *pReal_cut_position, status);

	PvpDisk_PowerOFFForFile(file_name);

	return status;

}

/*===========================================================================*/
XSTATUS PANEL_CutAndSaveFile  ( _in_  XUCHAR* file_name,
								_in_  XUCHAR* save_file_name,
								_in_  XPOSITION_OFFSET offset_type,
								_in_  XDURATION duration,
								_out_ XDURATION *pReal_cut_position)
{
	XDEBUG_DEFINE_FUNC("PANEL_CutAndSaveFile")

	XSTATUS status=X_OK;
	XSTATUS cut_and_save_status=X_OK;
	XLOCATOR_FILE file_locator;
	XLOCATOR_FILE save_file_locator;
	XCDATA        xcdata_file_name;
	XCDATA        xcdata_save_file_name;
	XDURATION	  offsetDurationMeta=0;
	XDURATION     new_cut_point=0;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	XDEBUG_HIGH_REPORT_4(0u,"API call file(%s) save_file(%s) ofs_type(%d), duration(%d)",
		file_name, save_file_name, offset_type, duration);


	if (strcmp((char*)file_name,(char*)save_file_name) == 0 ){
		XDEBUG_ERROR_0(0u,"Both files have same name");
		return XSTATUS_ERROR;
	}

	xcdata_file_name.data = file_name;
	xcdata_file_name.length = strlen((char *)file_name);

	xcdata_save_file_name.data = save_file_name;
	xcdata_save_file_name.length = strlen((char *)save_file_name);

	XDEBUG_EXTBEFORE_3(0u, "XMW_LOCATOR_FILE_Make. file_name_length:%u, file_name:%s, file_open_type:%u",
		xcdata_file_name.length, xcdata_file_name.data, XFILE_OPEN_MODE_LINEAR_APPEND);

    status = XMW_LOCATOR_FILE_Make(	&xcdata_file_name,
		XFILE_OPEN_MODE_LINEAR_APPEND,
									&file_locator);

	TYPE2STR_EAPI_XLOCATOR_FILE(&file_locator, src_str);
	XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_FILE_Make. status:%d, xlocator:%s", status, src_str);
	
	PvpDisk_PowerONForFile(file_name);
	if (XDEBUG_CHECK1(status == X_OK))
	{
		status = XMW_LOCATOR_FILE_Make(	&xcdata_save_file_name,
			XFILE_OPEN_MODE_LINEAR_APPEND,
										&save_file_locator);
	}

	if (XDEBUG_CHECK1(status == X_OK))
	{
		TYPE2STR_EAPI_XLOCATOR_FILE(&file_locator, src_str);
		TYPE2STR_EAPI_XLOCATOR_FILE(&save_file_locator, dest_str);

		XDEBUG_EXTBEFORE_4(0u, "XMW_PROGRAM_CutAndSave. file_loc:%s, dest_file_loc:%s, offset_type:%d, cut_point:%d", 
				src_str, dest_str, offset_type, duration);

		cut_and_save_status = XMW_PROGRAM_CutAndSave(&file_locator,&save_file_locator,offset_type,duration, pReal_cut_position);

		XDEBUG_EXTAFTER_2(0u, "XMW_PROGRAM_CutAndSave. status:%d, real cut point:%d", cut_and_save_status, *pReal_cut_position);
	}

	XDEBUG_HIGH_REPORT_6(0u,"panel cut and save: file(%s) save_file(%s) ofs_type(%d), duration(%d), real_cut_pos(%d), stat(%d)",
		file_name, save_file_name, offset_type, duration, *pReal_cut_position, status);


	/* This is to patch a MDI/FS bug : they could be not synchronized */
	/* Sometimes, when the recording is stopped, the MDI and FS files are not synchronized */
	/* the record driver do cut the end of file to adjust the number of blocks */
	/* and the meta do not cut the end of the stream file and so the offsets are different */
	/* when PSC asks to cut it is relative to the MDI offset and this offset may be truncated to be sure */
	/* to cut into the file before its EOF */
	/* If the cut and save did return an error and if it's not a rename, that should be this case */
	if (XDEBUG_CHECK1(status == X_OK) && (cut_and_save_status != X_OK) &&
		(!((offset_type == XPOSITION_OFFSET_END) && (duration == 0))) )
	{

		/* Get the size of the source file MetaData offset = offsetDurationMeta */
		if (XDEBUG_CHECK1(status == X_OK))
		{
			TYPE2STR_EAPI_XLOCATOR_FILE(&file_locator, src_str);
			XDEBUG_EXTBEFORE_1(0u, "XMW_PROGRAM_GetDuration. file_loc:%s", src_str);

			status = XMW_PROGRAM_GetDuration((XLOCATOR_FILE *) &file_locator, &offsetDurationMeta);

			XDEBUG_EXTAFTER_2(0u, "XMW_PROGRAM_GetDuration. status:%d, duration:%d", status, offsetDurationMeta);
		}

		/* Condition to be in the bug case : */
		/* The cut position is close to the end of file (inferior to CUT_AND_SAVE_GUARD_OFFSET) */
		if (XDEBUG_CHECK1(status == X_OK)) {
			if ((duration <= offsetDurationMeta) && ((offsetDurationMeta - duration) <= CUT_AND_SAVE_GUARD_OFFSET)) {
				XDEBUG_LOW_REPORT_2(0u,"WARNING: The requested cut and save position : %d is close to the end of file: %d\n", duration, offsetDurationMeta);
				new_cut_point = (duration - CUT_AND_SAVE_GUARD_OFFSET);
				XDEBUG_LOW_REPORT_1(0u,"Setting duration to %d\n", duration);
				if (new_cut_point <= 0) {
					XDEBUG_LOW_REPORT_0(0u,"WARNING: the new cut point is negative !! No Cut performed");
				} else {
					TYPE2STR_EAPI_XLOCATOR_FILE(&file_locator, src_str);
					TYPE2STR_EAPI_XLOCATOR_FILE(&save_file_locator, dest_str);

					XDEBUG_EXTBEFORE_4(0u, "XMW_PROGRAM_CutAndSave. file_loc:%s, dest_file_loc:%s, offset_type:%d, cut_point:%d", 
							src_str, dest_str, offset_type, duration);
					
					status = XMW_PROGRAM_CutAndSave(&file_locator,&save_file_locator,offset_type,new_cut_point, pReal_cut_position);

					XDEBUG_EXTAFTER_2(0u, "XMW_PROGRAM_CutAndSave. status:%d, real cut point:%d", status, *pReal_cut_position);
				}
			} else {
			/* Marking it to error in case of cut and save failed */
				status = X_ERROR;
				XDEBUG_ERROR_0(0u,"WARNING: the cut failed and the condition to use the MDI/FS patch is not fulfilled");
			}
		}

		XDEBUG_HIGH_REPORT_6(0u,"panel cut and save: file(%s) save_file(%s) ofs_type(%d), duration(%d), real_cut_pos(%d), stat(%d)",
			file_name, save_file_name, offset_type, duration, *pReal_cut_position, status);
	}

	if (status != X_OK)
	{
		*pReal_cut_position = 0;
	}

	PvpDisk_PowerOFFForFile(file_name);

	return status;

}

#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
XSTATUS PANEL_RenameFile (_in_ XUCHAR* file_name,
						   _in_ XUCHAR* save_file_name)

{
    XSTATUS return_status = SAM_OK;
    XDEBUG_DEFINE_FUNC("PANEL_RenameFile");

    if (!strcmp((char*)file_name, (char*)save_file_name)){
        XDEBUG_ERROR_1(0u,"ERROR - Both file name are = %s \n",file_name);
        return XSTATUS_ERROR;
    }

    return_status = SAM_Rename(XDB_SAM_CLIENT_ID, file_name, save_file_name);

    return return_status;
}

/*===========================================================================*/
XSTATUS PANEL_DeleteFile  (_in_  XCHAR* file_name)
{
    XSTATUS return_status = SAM_OK;
    XCHAR tempName[FILE_FULL_PATH_LENGTH] = { '\0' };

    XDEBUG_DEFINE_FUNC("PANEL_DeleteFile");
    XDEBUG_HIGH_REPORT_1(0u,"API call file(%s)", file_name);

    sprintf(tempName, "%s/%s", file_name,REC_PMT_FILE_NAME);
    return_status = SAM_Delete(XDB_SAM_CLIENT_ID, tempName);

    if(return_status == SAM_OK)
    {
        sprintf(tempName, "%s/%s", file_name, REC_TS_FILE_NAME);
        return_status = SAM_Delete(XDB_SAM_CLIENT_ID, tempName);
    }

    if(return_status == SAM_OK)
    {
        sprintf(tempName, "%s/%s", file_name,REC_NAV_FILE_NAME);
        return_status = SAM_Delete(XDB_SAM_CLIENT_ID, tempName);	
    }

    if(return_status == SAM_OK)
        return_status = SAM_RmDir(XDB_SAM_CLIENT_ID, file_name);

    return return_status;
}
#else
/*===========================================================================*/
XSTATUS PANEL_RenameFile  (_in_ XUCHAR* file_name,
						   _in_ XUCHAR* save_file_name)
{
	XDEBUG_DEFINE_FUNC("PANEL_RenameFile")

	XSTATUS		status=X_OK;
	XDURATION	real_cut_position;

	XDEBUG_HIGH_REPORT_2(0u,"API call file(%s) save_file(%s)", file_name, save_file_name);

	if (!strcmp((char*)file_name,(char*)save_file_name)){
		XDEBUG_ERROR_1(0u,"ERROR - Both file name are = %s \n",file_name);
		return XSTATUS_ERROR;
	}

	status=PANEL_CutAndSaveFile  (file_name, save_file_name, XPOSITION_OFFSET_END, 0, &real_cut_position);

	XDEBUG_HIGH_REPORT_1(0u,"API ret status(%d)", status);

	return status;

}

/*===========================================================================*/

XSTATUS PANEL_DeleteFile  (_in_  XCHAR* file_name)
{
	XDEBUG_DEFINE_FUNC("PANEL_DeleteFile")

	XLOCATOR_FILE	file_locator;
	XSTATUS			status=X_OK;
	XCDATA			xcdata_file_name;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	XDEBUG_HIGH_REPORT_1(0u,"API call file(%s)", file_name);

	xcdata_file_name.data = (unsigned char *)file_name;
	xcdata_file_name.length = strlen((char *)file_name);

	XDEBUG_EXTBEFORE_3(0u, "XMW_LOCATOR_FILE_Make. file_name_length:%u, file_name:%s, file_open_type:%u",
		xcdata_file_name.length, xcdata_file_name.data, XFILE_OPEN_MODE_LINEAR_APPEND);

    status = XMW_LOCATOR_FILE_Make(	&xcdata_file_name,
		XFILE_OPEN_MODE_LINEAR_APPEND,
									&file_locator);
	
	TYPE2STR_EAPI_XLOCATOR_FILE(&file_locator, src_str);
	XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_FILE_Make. status:%d, xlocator:%s", status, src_str);

	PvpDisk_PowerONForFile((XUCHAR*)file_name);
	if (XDEBUG_CHECK1(status == X_OK))
	{
        TYPE2STR_EAPI_XLOCATOR_FILE(&file_locator, src_str);
		XDEBUG_EXTBEFORE_1(0u, "XMW_PROGRAM_Delete. file_loc:%s" ,src_str);

		status = XMW_PROGRAM_Delete(&file_locator);

		XDEBUG_EXTAFTER_1(0u, "XMW_PROGRAM_Delete. status:%d", status);
	}

	/* Sara requested that the PANEL this hide error from the PSC */
	status = X_OK;

	XDEBUG_HIGH_REPORT_1(0u,"API ret status(%d)", status);

	PvpDisk_PowerOFFForFile((XUCHAR*)file_name);

	return status;

}
#endif /* XTVSER_ENABLE_ANDROID_PLATFORM */



/*===========================================================================*/
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
#include <sys/stat.h>
#endif
/*===========================================================================*/
XSTATUS PANEL_GetFileSize (_in_  XUCHAR* file_name,
						   _out_ XULONG *pSize)
{
	XDEBUG_DEFINE_FUNC("PANEL_GetFileSize")
	XSTATUS status=X_OK;
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
	XLOCATOR_FILE file_locator;
	XCDATA			xcdata_file_name;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	XDEBUG_HIGH_REPORT_1(0u,"API call file(%s)", file_name);

	xcdata_file_name.data = file_name;
	xcdata_file_name.length = strlen((char *)file_name);

	XDEBUG_EXTBEFORE_3(0u, "XMW_LOCATOR_FILE_Make. file_name_length:%u, file_name:%s, file_open_type:%u",
		xcdata_file_name.length, xcdata_file_name.data, XFILE_OPEN_MODE_LINEAR_APPEND);

	status = XMW_LOCATOR_FILE_Make(	&xcdata_file_name,
		XFILE_OPEN_MODE_LINEAR_APPEND,
		&file_locator);
	
	TYPE2STR_EAPI_XLOCATOR_FILE(&file_locator, src_str);
	XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_FILE_Make. status:%d, xlocator:%s", status, src_str);

	PvpDisk_PowerONForFile(file_name);
	if (XDEBUG_CHECK1(status == X_OK))
	{
		TYPE2STR_EAPI_XLOCATOR_FILE(&file_locator, src_str);
		XDEBUG_EXTBEFORE_1(0u, "XMW_PROGRAM_GetSize. file_loc:%s", src_str);

		status = XMW_PROGRAM_GetSize(&file_locator,pSize);

		XDEBUG_EXTAFTER_2(0u, "XMW_PROGRAM_GetDuration. status:%d, size in kb:%u", status, *pSize);
	}

	if (status != X_OK)
	{
		*pSize = 0;

		/* Sara requested that the PANEL this hide error from the PSC */
		status = X_OK;
	}


	XDEBUG_HIGH_REPORT_2(0u,"API ret size(%d) status(%d)", *pSize, status);

	PvpDisk_PowerOFFForFile(file_name);
#else
	XUCHAR filename[FILE_FULL_PATH_LENGTH];
	struct stat file_status;
	sprintf(filename,"%s/%s", file_name, REC_TS_FILE_NAME);
	stat(filename, &file_status);
	*pSize = file_status.st_size/1024;
	XDEBUG_LOW_REPORT_2(0u,"API ret size(%d) status(%d)", *pSize, status);
#endif
	return status;

}

/*===========================================================================*/
XSTATUS PANEL_IsFileExist (_in_  XUCHAR* file_name,
						   _out_ XBOOL *pIs_exist)
{
	XDEBUG_DEFINE_FUNC("PANEL_IsFileExist")

	XSTATUS status=X_OK;
	XLOCATOR_FILE file_locator;
	XCDATA			xcdata_file_name;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	XDEBUG_HIGH_REPORT_1(0u,"API call file(%s)", file_name);

	xcdata_file_name.data = file_name;
	xcdata_file_name.length = strlen((char *)file_name);

	XDEBUG_EXTBEFORE_3(0u, "XMW_LOCATOR_FILE_Make. file_name_length:%u, file_name:%s, file_open_type:%u",
		xcdata_file_name.length, xcdata_file_name.data, XFILE_OPEN_MODE_LINEAR_APPEND);

    status = XMW_LOCATOR_FILE_Make(&xcdata_file_name,
		XFILE_OPEN_MODE_LINEAR_APPEND,
		&file_locator);

	TYPE2STR_EAPI_XLOCATOR_FILE(&file_locator, src_str);
	XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_FILE_Make. status:%d, xlocator:%s", status, src_str);

	PvpDisk_PowerONForFile(file_name);
	if (XDEBUG_CHECK1(status == X_OK))
	{
		TYPE2STR_EAPI_XLOCATOR_FILE(&file_locator, src_str);
		XDEBUG_EXTBEFORE_1(0u, "XMW_PROGRAM_IsExist. file_loc:%s", src_str);
		
		status = XMW_PROGRAM_IsExist(&file_locator,pIs_exist);
		
		XDEBUG_EXTAFTER_2(0u, "XMW_PROGRAM_IsExist. status:%d, is exist:%s", status, XBOOL_TO_STRING(*pIs_exist));
	}

	if (status != X_OK)
	{
		*pIs_exist = XFALSE;

		/* Sara requested that the PANEL this hide error from the PSC */
		status = X_OK;
	}


	XDEBUG_HIGH_REPORT_2(0u,"API ret is_exist(%d) status(%d)", *pIs_exist, status);

	PvpDisk_PowerOFFForFile(file_name);

	return status;

}


PRVFUNC XSTATUS PvpDisk_PowerONForFile(_in_  XUCHAR* file_name)
{

	XDEBUG_DEFINE_FUNC("PvpDisk_PowerONForFile")
		
	XSTATUS stat = X_OK;
	XPVR_DRIVE_HANDLE drive_handle;
	XDEVMAN_LOGICAL_DEVICE_HANDLE	hLDevice = XDEVMAN_ILLEGAL_HANDLE;
	XDEVMAN_LOGICAL_DEVICE_INFO devInfo;
	 
	if (stat == X_OK) {
/* TBD - to change to appropriate one while supporting more than one internal PVRable drives */
#ifndef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK

		UNUSED_ARG(file_name) 

		stat = XINIT_GetPVRLogicalDeviceHandle(&hLDevice);
		if(hLDevice == XDEVMAN_ILLEGAL_HANDLE){
			XDEBUG_WARNING_0 (0u,"Got illegal device handle ");
			XDEBUG_ASSERT_ZERO("hLDevice == XDEVMAN_ILLEGAL_HANDLE");
			stat = X_ERROR;
		}
		if(stat == X_OK)
			stat = XDEVMAN_GetDeviceInfo(hLDevice,&devInfo);
#else

		strncpy((char*)devInfo.deviceSpec.diskInfo.driveLetter,(char*)file_name, DRIVE_LETTER_PREFIX_LEN - 1);
		devInfo.deviceSpec.diskInfo.driveLetter[DRIVE_LETTER_PREFIX_LEN - 1] = '\0';

#endif
			
		if(stat == X_OK)
			stat = PANEL_FindDriveHandle(devInfo.deviceSpec.diskInfo.driveLetter, &drive_handle);

		if(stat == X_OK)
			stat = PANEL_PowerDeviceON(E_XPVR_DRIVE_USER_RECORD_CAS_PVPDISK,drive_handle);


	}

	
	return stat;
	}
PRVFUNC XSTATUS PvpDisk_PowerOFFForFile(_in_  XUCHAR* file_name)
{	
	XDEBUG_DEFINE_FUNC("PvpDisk_PowerOFFForFile")
		
	XSTATUS stat = X_OK;
	XPVR_DRIVE_HANDLE drive_handle;
	XDEVMAN_LOGICAL_DEVICE_HANDLE	hLDevice = XDEVMAN_ILLEGAL_HANDLE;
	XDEVMAN_LOGICAL_DEVICE_INFO devInfo;
 
	if (stat == X_OK) {
	/* TBD - to change to appropriate one while supporting more than one internal PVRable drives */
#ifndef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK

		UNUSED_ARG(file_name)

		stat = XINIT_GetPVRLogicalDeviceHandle(&hLDevice);
		if(hLDevice == XDEVMAN_ILLEGAL_HANDLE){
			XDEBUG_WARNING_0 (0u,"Got illegal device handle ");
			XDEBUG_ASSERT_ZERO("hLDevice == XDEVMAN_ILLEGAL_HANDLE");
			stat = X_ERROR;
		}
		if(stat == X_OK)
			stat = XDEVMAN_GetDeviceInfo(hLDevice,&devInfo);
#else

		strncpy((char*)devInfo.deviceSpec.diskInfo.driveLetter,(char*)file_name, DRIVE_LETTER_PREFIX_LEN - 1);
		devInfo.deviceSpec.diskInfo.driveLetter[DRIVE_LETTER_PREFIX_LEN - 1] = '\0';

#endif

				
		if(stat == X_OK)
			stat = PANEL_FindDriveHandle(devInfo.deviceSpec.diskInfo.driveLetter, &drive_handle);

		if(stat == X_OK)
				stat = PANEL_PowerDeviceOFF(E_XPVR_DRIVE_USER_RECORD_CAS_PVPDISK,drive_handle);
	}

		
	return stat;
}

/* PATCH XTV-PVR */
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM

static XCONMGR_MESSAGE msg;

XSTATUS X48_PostDiskDetection(void)
{
    static int notified = 0;
    XSTATUS stat = X_OK;

    if (notified == 0)
    /*Added following code for to simulate the HDD insertion. Later will be replaced by the android notification */
    {
        __android_log_print(3, __FUNCTION__, "%s:%d posting dummy device notification",__FILE__, __LINE__);
        notified = 1;

        memset(&msg,0x00, sizeof(XCONMGR_MESSAGE));
        msg.event= XCONMGR_DEV_ADD;
        msg.dev_desc = E_XDEVMAN_PHYSICAL_DEVICE_TYPE_MASS_STORAGE_GENERIC;
        strcpy(msg.usb_port,"0.0");
        strcpy(msg.device_name,"pvr");
        strcpy(msg.sysfs_dev,"");
        msg.sect_size = 4096;
        msg.num_sect_hi = 0;
        msg.num_sect_lo = 732421;
        X48_CONMGR_NotifyEvent(&msg);
    }
    return stat;
}
#endif

