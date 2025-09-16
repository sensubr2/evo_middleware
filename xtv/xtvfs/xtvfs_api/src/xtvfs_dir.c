/*****************************************************************************\
   Copyright (c) Cisco Systems, Inc. 2014- 
  P R O P R I E T A R Y & C O N F I D E N T I A L
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  ===========================================================================

  \Implementation details: XTVFS API implementation.

  	Project:	XTV
	Module:		XTVFS
    File:       xtvfs_dir.c
    Author:     ALamdan, Semion Zak, Ofer Ben-Eliyahu
 
  	Description:  XTVFS Directories API .

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <string.h>
#else
#include <linux/string.h>
#endif

#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif

/* project include files */
#include "xtvdisk.h"
#include "xtvhdwrap.h"
#include "inout.h"
#include "xtvfs_xdebug.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define MAX_RECURSIVE_DIR_DEPTH 6


XDEBUG_DEFINE_FILE("xtvfs_dir.c",XFS) 

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* version string_for WHAT.COM */
/*static const char *VersionString = "@(#)XXX_TEMPLATE: version 1.00a "__DATE__" " __TIME__;*/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
XTVFSSTATUS XTVFS_DelDir(char *DirectoryPath);
XTVFSSTATUS XTVFS_GetDirSize(char *DirectoryPath,XI64 *DirSize);
XTVFSSTATUS XTVFS_GetDirSizeRecursive(char *DirectoryPath,XI64 *DirSize);
static XTVFSSTATUS XtvfsGetDirSizeRecursive(char *DirectoryPath,XI64 *DirSize, int CurrentDepth);

int valid_sfn(char *filename);
static XTVFSSTATUS XtvfsVerifyStatusObject(xtvfsStatusObject *statobj);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_MkDirEx"
#undef FTIME_
#define FTIME_ XTVFS_MkDirEx_Time_

XTVFSSTATUS XTVFS_MkDirEx(char *path, int context)
{
	unsigned long FTIME_=0; /* This initialization is in order to avoid a warning. Because there is XERR_CHECK_RAISE
							     before the In macro, which initializes FTIME_. In the cleanup section there is the Out macro 
							     which uses FTIME_*/
	XTVFSSTATUS   status = XTVFS_ERROR;
	int			  semTaken = FALSE ; 
    int           ppartno;
	XDEBUG_DEFINE_FUNC(XTVFS_MkDirEx); 
	XDEBUG_APIENTER_2(0u,"path=%s,context=%d",path,context); 

	/*Check XTVFS is initialized*/
	CHECK_XTVFS_INIT("XTVFS_MkDirEx")
    /*Get ppartno from path and check validation */
    CHECK_PPART_LETTER(ppartno,path,context,"XTVFS_MkDirEx") 
	/*Check that ppartno indicates an initialized physical partition*/
    CHECK_PPART_INIT("XTVFS_MkDirEx",ppartno)

#ifndef VFAT
	/* Check routine argument : path name */
	XERR_CHECK_RAISE(valid_sfn(path), status, XTVFS_E_ARGUMENT); 
#endif
	In(ppartno)
	semTaken = TRUE; 
    /* Create the directory */
	status = pc_mkdir(path, context);
	XERR_GO(XTVFS_SUCCEED == status); 
	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	if (TRUE == semTaken) {
		Out(ppartno,FNAME_,  FTIME_);
	}
	XDEBUG_APIEXIT_1(0u,"status=0x%x",status); 
	SetContextErr(context, status);
	return status;
}
/*===========================================================================*/
XTVFSSTATUS XTVFS_MkDir(char *path)
{
	XTVFSSTATUS status;
	int         context;

#ifdef ENABLE_ANDROID_SUPPORT
	return 0;
#endif
	/* Android yet to add the code for directory removal*/
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
	return XTVFS_SUCCEED;
#endif
	context = GetUserContext();
	status = XTVFS_MkDirEx(path, context);
	return status;
}

/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_RmDir1"
#undef FTIME_
#define FTIME_ XTVFS_RmDir1_Time_
XTVFSSTATUS XTVFS_RmDir1(char *path)
{
	unsigned long FTIME_;
	XTVFSSTATUS 	status;
    int           	ppartno;
	int         context;
	
	context = GetUserContext();
    /*Get ppartno from path and check validation */
    CHECK_PPART_LETTER(ppartno,path,context,"XTVFS_RmDirEx") 
	In(ppartno)
	status = pc_rmdir(path);
	Out(ppartno,FNAME_,  FTIME_);
	return status;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_RmDir(char *path)
{
	XTVFSSTATUS status;
	int         context;
#ifdef ENABLE_ANDROID_SUPPORT
	return 0;
#endif
	context = GetUserContext();
	status = XTVFS_RmDirEx(path, context);
	return status;
}
/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_RmDirEx"
#undef FTIME_
#define FTIME_ XTVFS_RmDirEx_Time_

XTVFSSTATUS XTVFS_RmDirEx(char *path, int context)
{
	unsigned long FTIME_= 0;/* This initialization is in order to avoid a warning. Because there is XERR_CHECK_RAISE
							     before the In macro, which initializes FTIME_. In the cleanup section there is the Out macro 
							     which uses FTIME_*/
	XTVFSSTATUS   status = XTVFS_ERROR;
    int           ppartno;
	int			  semTaken = FALSE ; 
	XDEBUG_DEFINE_FUNC(XTVFS_RmDirEx); 
	XDEBUG_APIENTER_2(0u,"path=%s,context=%d",path,context);

	/*Check XTVFS is initialized*/
	CHECK_XTVFS_INIT("XTVFS_RmDirEx")
    /*Get ppartno from path and check validation */
    CHECK_PPART_LETTER(ppartno,path,context,"XTVFS_RmDirEx") 
	/*Check that ppartno indicates an initialized physical partition*/
    CHECK_PPART_INIT("XTVFS_RmDirEx",ppartno)

#ifndef VFAT
	/* Check routine argument : path name */
	XERR_CHECK_RAISE(valid_sfn(path), status,XTVFS_E_ARGUMENT); 
#endif
	In(ppartno)
	semTaken = TRUE ; 
	/* Remove the directory (and delete files within the directory and sub-directories) */
	status = pc_deltree(path, context);
	if (status){
		XDEBUG_ERROR_0(0u,"removal of the directory has failed");
		if (XTVFS_E_ACCESS == status){
			/* Try to delete the direcotry as a file. This is for the case where a reboot has occured
			    in the middle of the directory creation process */
			XDEBUG_LOW_REPORT_0(0u,"Trying to remove the directory as a file"); 			
			status = pc_unlink(path, context);
			XERR_GO(XTVFS_SUCCEED == status); 
		} else {
			XERR_GO(XTVFS_SUCCEED == status);
		}
	}
	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	if (TRUE == semTaken) {
		Out(ppartno,FNAME_,  FTIME_);
	}
	XDEBUG_APIEXIT_1(0u,"status=0x%x",status);
	SetContextErr(context, status);
	return status;
}
/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XFS_IsDir"
#undef FTIME_
#define FTIME_ XFS_IsDir_Time_

XTVFSSTATUS XFS_IsDir(char *path, int *b_dir)
{
	unsigned long FTIME_;
	int           context = ILLEGAL_CONTEXT;
	XTVFSSTATUS   status;
    int           ppartno;
	XDEBUG_DEFINE_FUNC(XFS_IsDir); 
	XDEBUG_APIENTER_2(0u,"path=%s,b_dir=%p",path,b_dir); 

	/*Check XTVFS is initialized*/
	CHECK_XTVFS_INIT("XFS_IsDir")
    /*Get ppartno from path and check validation */
    CHECK_PPART_LETTER(ppartno,path,context,"XFS_IsDir") 
	/*Check that ppartno indicates an initialized physical partition*/
    CHECK_PPART_INIT("XFS_IsDir",ppartno)

    /* If path = "." or path =".." - these are directories, exit with succeed */
	if(pc_isdot(path, 0) || pc_isdotdot(path, 0)) {
		*b_dir = 1;
		XDEBUG_APIEXIT_1(0u,"status=XTVFS_SUCCEED,*b_dir=%d",*b_dir); 
		return XTVFS_SUCCEED;
	}
#ifndef VFAT
	/* Check routine argument : path */
	if(!valid_sfn(path)) {
		XDBG_Printf("SZ@NDS XFS_IsDir:wrong short path name (!8.3) %s \n",path);
		XDEBUG_APIEXIT_1(0u,"status=XTVFS_E_ARGUMENT,*b_dir=%d",*b_dir); 
		set_errno(XTVFS_E_ARGUMENT);
		return XTVFS_E_ARGUMENT;
	}
#endif
	In(ppartno)
	/* Check if path name is a directory */
	status = pc_isdir(path, b_dir, context);
	Out(ppartno,FNAME_,  FTIME_);
	XDEBUG_APIEXIT_2(0u,"status=0x%x,*b_dir=%d",status,*b_dir); 
	set_errno(status);
	return status;
}
/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_setContextCWD"
#undef FTIME_
#define FTIME_ XTVFS_setContextCWD_Time_

XTVFSSTATUS XTVFS_setContextCWD(int context, char *path)
{
	XTVFSSTATUS   status = XTVFS_ERROR;
	int           bwasChanged;
    int           new_ppartno;
	XDEBUG_DEFINE_FUNC(XTVFS_setContextCWD); 
	XDEBUG_APIENTER_2(0u,"context=%d,path=%s",context,path);

	/*Check XTVFS is initialized*/
	CHECK_XTVFS_INIT("XTVFS_setContextCWD")
    /*Get ppartno from path and check validation */
    CHECK_PPART_LETTER(new_ppartno,path,context,"XTVFS_setContextCWD") 
	/*Check that ppartno indicates an initialized physical partition*/
    CHECK_PPART_INIT("XTVFS_setContextCWD",new_ppartno)
	/* Set the Current Working Directory to path name */
	status = pc_set_cwd(path, &bwasChanged, context);
	XERR_GO(XTVFS_SUCCEED == status); 
	status = XTVFS_SUCCEED; 
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_1(0u,"status=0x%x",status); 
	SetContextErr(context, status);
	return status;
}
/*===========================================================================*/
XTVFSSTATUS XTVFS_setCWD(char *path)
{
    XTVFSSTATUS status = XTVFS_ERROR;
	int         context;
	XDEBUG_DEFINE_FUNC(XTVFS_setCWD); 
	XDEBUG_APIENTER_1(0u,"path=%s",path); 
	context = GetUserContext();
	status = XTVFS_setContextCWD(context, path);
	XERR_GO(XTVFS_SUCCEED == status); 
	status = XTVFS_SUCCEED ;
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_1(0u,"status=0x%x",status); 
	return status;
}
/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_GFirstEx"
#undef FTIME_
#define FTIME_ XTVFS_GFirstEx_Time_

/* XTVFS_GFirstEx skeep hidden files*/
XTVFSSTATUS XTVFS_GFirstEx( xtvfsStatusObject *statobj,char *pattern, int context)
{
	unsigned long FTIME_;
	XTVFSSTATUS   status = XTVFS_ERROR;
	int           ppartno ;
	int           should_ignore_hidden_files = TRUE;
	XDEBUG_DEFINE_FUNC(XTVFS_GFirstEx);
	XDEBUG_APIENTER_3(0u, "statobj=%p,pattern=%s,context=%d",statobj,pattern,context); 

	/*Check XTVFS is initialized*/
	CHECK_XTVFS_INIT("XTVFS_GFirstEx")
    /*Get ppartno from path and check validation */
    CHECK_PPART_LETTER(ppartno,pattern,context,"XTVFS_GFirstEx") 

	In(ppartno)
	/* Get stats on the first file to match a pattern */
	status = pc_gfirst((DSTAT*)statobj,pattern, context, should_ignore_hidden_files);
	Out(ppartno,FNAME_,  FTIME_);
	/*Check that ppartno inidcates an initialized physical partition*/
    CHECK_PPART_INIT("XTVFS_GFirstEx",ppartno)

	SetContextErr(context, status);
	/* This change of error status is required, as this is old behavior.
		in order to change this all client modules that use this function,
		must be checked that they use the error code correctly.
	*/
	status = status ? XTVFS_ERROR : XTVFS_SUCCEED;
	XDEBUG_APIEXIT_1(0u,"status=0x%x",status); 
	return status;
}
/*===========================================================================*/
XTVFSSTATUS XTVFS_GFirst( xtvfsStatusObject *statobj,char *pattern)
{
	XTVFSSTATUS status;
	status = XTVFS_GFirstEx( statobj, pattern, ILLEGAL_CONTEXT);
	return status;
}
/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_GNext"
#undef FTIME_
#define FTIME_ XTVFS_GNext_Time_

/* XTVFS_GNext skeep hidden files*/
XTVFSSTATUS XTVFS_GNext(xtvfsStatusObject *statobj)
{
	unsigned long FTIME_;
	XTVFSSTATUS   status = XTVFS_ERROR;
	DROBJ         *pmom = 0;
	int           ppartno;
	int			  pc_gnext_retval ; 	
	int           should_ignore_hidden_files = TRUE;
	XDEBUG_DEFINE_FUNC(XTVFS_GNext) ;
	XDEBUG_APIENTER_1(0u,"statobj=%p",statobj); 

	/*Check XTVFS is initialized*/
	XERR_CHECK_RAISE(XtvFsInitialised(), status, XTVFS_E_INIT); 

	/* Verify validation of statobj , returned by XTVFS_GFirst or XTVFS_GNext */
	status = XtvfsVerifyStatusObject(statobj);
	XERR_GO(XTVFS_SUCCEED == status); 

	/*Get Mom directory*/
    pmom = (DROBJ*)((DSTAT*)statobj)->pmom;
	/*Get ppartno from mom DROBJ*/
	ppartno = LPART_TO_PPART_NUMBER(pmom->plpart);
	
	/*Check that ppartno indicates an initialized physical partition*/
	XERR_CHECK_RAISE(IS_OPEN_PPART(ppartno), status, XTVFS_E_DEVICE); 

	In(ppartno)
    /* Get stats on the next file to match a pattern */
	pc_gnext_retval = pc_gnext((DSTAT*)statobj, should_ignore_hidden_files);
	Out(ppartno,FNAME_,  FTIME_);
	XERR_CHECK_RAISE_S( 0 != pc_gnext_retval,status,XTVFS_ERROR) ; 
	status = XTVFS_SUCCEED; 
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_1(0u,"status=0x%x",status); 
	set_errno(status);
	return status;
}
/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_GDone"
#undef FTIME_
#define FTIME_ XTVFS_GDone_Time_

XTVFSSTATUS XTVFS_GDone(xtvfsStatusObject *statobj)
{
	unsigned long FTIME_;
	XTVFSSTATUS   status= XTVFS_ERROR;
	DROBJ         *pmom = 0 ;
	int           ppartno;
	XDEBUG_DEFINE_FUNC(XTVFS_GDone); 
	XDEBUG_APIENTER_1(0u,"statobj=%p",statobj); 
	/*Check XTVFS is initialized*/
	CHECK_XTVFS_INIT("XTVFS_GDone")

	/* Verify validation of statobj , returned by XTVFS_GFirst or XTVFS_GNext */
	status = XtvfsVerifyStatusObject(statobj);
	XERR_GO(XTVFS_SUCCEED == status);

	/*Get Mom directory*/
    pmom = (DROBJ*)((DSTAT*)statobj)->pmom;
	/*Get ppartno from mom DROBJ*/
	ppartno = LPART_TO_PPART_NUMBER(pmom->plpart);

	/*Check that ppartno indicates an initialized physical partition*/
    CHECK_PPART_INIT("XTVFS_GDone",ppartno)

	In(ppartno)
    /* Free resources used by pc_gfirst/pc_gnext */
	pc_gdone((DSTAT*)statobj);
	Out(ppartno,FNAME_,  FTIME_);
	status = XTVFS_SUCCEED; 
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_1(0u,"status=0x%x",status); 
	set_errno(status);
	return(status);
}
/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_EnumerateEx"
#undef FTIME_
#define FTIME_ XTVFS_EnumerateEx_Time_

XTVFSSTATUS XTVFS_EnumerateEx(char *root_search,int match_flags,char *match_pattern,int maxdepth,int context, XTVENUMCB pxtvenumcb)
{
	unsigned long FTIME_;
	char          *from_path_buffer, *from_pattern_buffer, *spath_buffer, *dpath_buffer;
	XTVFSSTATUS   status = XTVFS_ERROR;
	BLKBUFF       *pblkbuf[2];
	int			  semTaken = FALSE; 
	int			  firstBlockTaken = FALSE  ;
	int			  secondBlockTaken = FALSE ; 
    int           ppartno;
	XDEBUG_DEFINE_FUNC(XTVFS_EnumerateEx); 
	XDEBUG_APIENTER_6(0u,"root_search=%s,match_flags=%d,match_pattern=%s,maxdepth=%d,context=%d,pxtvenumcb=%p",root_search,match_flags,match_pattern,maxdepth,context,pxtvenumcb);

	/*Check XTVFS is initialized*/
	CHECK_XTVFS_INIT("XTVFS_EnumerateEx")
    /*Get ppartno from path and check validation */
    CHECK_PPART_LETTER(ppartno,root_search,ILLEGAL_CONTEXT,"XTVFS_EnumerateEx") 
	/*Check that ppartno indicates an initialized physical partition*/
    CHECK_PPART_INIT("XTVFS_EnumerateEx",ppartno)
	
	In(ppartno)
	semTaken = TRUE; 
	status = pc_scratch_blk(&pblkbuf[0]);
	XERR_GO(XTVFS_SUCCEED == status); 
	firstBlockTaken = TRUE; 
	status = pc_scratch_blk(&pblkbuf[1]);
	XERR_GO(XTVFS_SUCCEED == status); 
	secondBlockTaken = TRUE; 

	from_path_buffer	= (char*)(pblkbuf[0]->data);
	from_pattern_buffer = from_path_buffer + 256;
	spath_buffer = (char*)(pblkbuf[1]->data);
	dpath_buffer = spath_buffer + 256;
	/* Get list of all directory entries that match the specified rules */ 
	status = pc_enumerate(from_path_buffer,from_pattern_buffer,spath_buffer,dpath_buffer,
						root_search,(word)match_flags, match_pattern,maxdepth, context, (PENUMCALLBACK)pxtvenumcb);
	XERR_GO(XTVFS_SUCCEED == status); 
	status = XTVFS_SUCCEED; 
XDEBUG_EXIT_POINT
	/* Free the memory scratch blocks */
	if (TRUE == firstBlockTaken) {
		pc_free_buf(pblkbuf[0], 1);
	}
	if (TRUE == secondBlockTaken) {
		pc_free_buf(pblkbuf[1], 1);
	}
	if (TRUE == semTaken) {
		Out(ppartno,FNAME_,  FTIME_);
	}
	XDEBUG_APIEXIT_1(0u,"status=0x%x",status);
	SetContextErr(context, status);
	return status;
}
/*===========================================================================*/
XTVFSSTATUS XTVFS_Enumerate(char *root_search,int match_flags,char *match_pattern,
							int maxdepth, XTVENUMCB pxtvenumcb)
{
	XTVFSSTATUS status;
	XDEBUG_DEFINE_FUNC(XTVFS_Enumerate) ;
	XDEBUG_APIENTER_5(0u,"root_search=%s,match_flags=%d,match_pattern=%s,maxdepth=%d,pxtvenumcb=%p",root_search, match_flags,
		match_pattern,maxdepth,pxtvenumcb);
	status = XTVFS_EnumerateEx(root_search, match_flags,match_pattern, maxdepth, ILLEGAL_CONTEXT, pxtvenumcb);
	XDEBUG_APIEXIT_1(0u,"status=0x%x",status);
	return status;
}
/*===========================================================================*/
XTVFSSTATUS XTVFS_getCWD(char *path)
{
	XTVFSSTATUS status= XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(XTVFS_getCWD); 
	XDEBUG_APIENTER_1(0u,"path=%s",path); 
	status = XTVFS_getContextCWD(ILLEGAL_CONTEXT, path);
	XERR_GO(XTVFS_SUCCEED == status); 
	status = XTVFS_SUCCEED; 
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_1(0u,"status=0x%x",status); 
	return status;
}
/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_getContextCWD"
#undef FTIME_
#define FTIME_ XTVFS_getContextCWD_Time_

XTVFSSTATUS XTVFS_getContextCWD(int context, char *path)
{
	XTVFSSTATUS status = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(XTVFS_getContextCWD); 
	XDEBUG_APIENTER_2(0u,"context=%d,path=%s",context,path); 
	/*Check XTVFS is initialized*/
	CHECK_XTVFS_INIT("XTVFS_getContextCWD")

	status =  XtvfsGetContextCWDWithoutLock(context,path);
	XERR_GO(XTVFS_SUCCEED == status); 
	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_1(0u,"status=0x%x",status); 
	SetContextErr(context, status);
	return status;

}
/*===========================================================================*/
XTVFSSTATUS XTVFS_GetDirSize(char *DirectoryPath,XI64 *DirSize)
{
	XTVFSSTATUS			status;
	char				buffer[80];
	xtvfsStatusObject	status_obj;
    int                 ppartno;
	XDEBUG_DEFINE_FUNC(XTVFS_GetDirSize); 
	XDEBUG_APIENTER_2(0u,"DirectoryPath=%s,DirSize=%p",DirectoryPath,DirSize);

	/* Check caller did not pass too long DirectoryPath */
	if ((strlen(DirectoryPath)+2) > (sizeof(buffer)-1)) {
		return XTVFS_E_ARGUMENT;
	}
	/*Check XTVFS is initialized*/
	CHECK_XTVFS_INIT("XTVFS_GetDirSize")

	/*Check that the path is OK and extract ppartno*/
    CHECK_PPART_LETTER(ppartno,DirectoryPath,ILLEGAL_CONTEXT,"XTVFS_GetDirSize") 
	
	/*Check that ppartno indicates an initialized physical partition*/
    CHECK_PPART_INIT("XTVFS_GetDirSize",ppartno)

	/*Initialize status object */
	memset(&status_obj,0,sizeof(status_obj));

	XI64SetLong(DirSize,0,0);
	strcpy (buffer,DirectoryPath);
	strcat(buffer,"\\*");
    /* Get stats on the first file in the directory */
	status = XTVFS_GFirst(&status_obj,buffer);
	XERR_CHECK_RAISE(XTVFS_SUCCEED == status, status, XTVFS_ERROR); 
	/* While there are more files in the directory */
	while (XTVFS_SUCCEED == status) {
#ifdef XTVFS_FULL_DEBUG
		XDBG_Printf(" %s %s \n",status_obj.filename, XI64ToChar(&status_obj.fsize));
#endif
		/* Add the files size to the accumulate directory size DirSize */
		XI64Add(DirSize,DirSize,&status_obj.fsize);
		/* Get stats on the next file in the directory */
		status = XTVFS_GNext(&status_obj);
	}
    /* Free resources used by XTVFS_GFirst amd XTVFS_GNext */
	status = XTVFS_GDone(&status_obj);
	if (status) {
		XDBG_Printf("XTVFS::XTVFS_GetDirSize :  XTVFS_GDone failed \n");
	}
	status = XTVFS_SUCCEED; 
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_2(0u,"status=0x%x,DirSize=%s",status,XI64ToChar(DirSize));
	set_errno(status);
	return status;
}
/*===========================================================================*/
/*===========================================================================*/
XTVFSSTATUS XTVFS_GetDirSizeRecursive(char *DirectoryPath,XI64 *DirSize)
{
    
	XTVFSSTATUS			status;

	XDEBUG_DEFINE_FUNC(XTVFS_GetDirSizeRecursive); 
	XDEBUG_APIENTER_1(0u,"DirectoryPath=%s",DirectoryPath);

    status = XtvfsGetDirSizeRecursive(DirectoryPath, DirSize,0);

    if (status != XTVFS_SUCCEED)
    {
        XI64SetLong(DirSize,0,0);
    }

	XDEBUG_APIEXIT_2(0u,"status=0x%x,DirSize=%s",status,XI64ToChar(DirSize));
    return status;
}

static XTVFSSTATUS XtvfsGetDirSizeRecursive(char *DirectoryPath, XI64 *DirSize, int CurrentDepth)
{
	XTVFSSTATUS			status;
	char				buffer[EMAXPATH];
	xtvfsStatusObject	status_obj;
    int                 ppartno,len;
    XI64 dir_size;
    Nboolean            is_dir;
    /* Since full_name is used to store the string in the format of "path\\filename", it's size
    should include two more for '\\' and 15 more for <filename> as defined in struct xtvfsStatusObject of xtvfsapi.h */
    char                full_name[EMAXPATH + 15 + 2];
    
	XDEBUG_DEFINE_FUNC(XtvfsGetDirSizeRecursive);
	#ifdef ENABLE_LP64_SUPPORT
	XDEBUG_LOW_REPORT_4(0u,"DirectoryPath=%s, CurrentDepth=%d &status=%08x %d", DirectoryPath, CurrentDepth, (uintptr_t)&status, (uintptr_t)&status);
	#else
	XDEBUG_LOW_REPORT_4(0u,"DirectoryPath=%s, CurrentDepth=%d &status=%08x %d", DirectoryPath, CurrentDepth, (int)&status, (int)&status);
	#endif

	/* Check caller did not pass too long DirectoryPath */
	XERR_CHECK_RAISE((strlen(DirectoryPath)+2 < sizeof(buffer)), status, XTVFS_E_ARGUMENT);

	/*Check XTVFS is initialized*/
	CHECK_XTVFS_INIT("XtvfsGetDirSizeRecursive")

	/*Check that the path is OK and extract ppartno*/
    CHECK_PPART_LETTER(ppartno,DirectoryPath,ILLEGAL_CONTEXT,"XtvfsGetDirSizeRecursive") 
	
	/*Check that ppartno indicates an initialized physical partition*/
    CHECK_PPART_INIT("XtvfsGetDirSizeRecursive",ppartno)

	/*Initialize status object */
	memset(&status_obj,0,sizeof(status_obj));

	XI64SetLong(DirSize,0,0);
	XI64SetLong(&dir_size,0,0);
    
	strcpy (buffer,DirectoryPath);
	strcat(buffer,"\\*");

    /* Verify that the directory depth is smaller than   MAX_RECURSIVE_DIR_DEPTH */  
    XERR_CHECK_RAISE(CurrentDepth <= MAX_RECURSIVE_DIR_DEPTH, status, XTVFS_E_ARGUMENT);
    
    /* Get stats on the first file in the directory */
	status = XTVFS_GFirst(&status_obj,buffer);
	XERR_CHECK_RAISE(XTVFS_SUCCEED == status, status, XTVFS_ERROR); 
	/* While there are more files in the directory */
    
	while (XTVFS_SUCCEED == status) 
	{
		len = strlen(status_obj.path);

		if (len && (status_obj.path[len-1]!='\\') )
		{
			/* check added because of MISRA warning.  Since file already exists - it has to be less than EMAXPATH, I think */
			XERR_CHECK_RAISE( ((len + strlen(status_obj.filename) + 2) < EMAXPATH), status, XTVFS_ERROR); 
			sprintf(full_name, "%s\\%s", status_obj.path, status_obj.filename);
		}
		else
		{
			/* check added because of MISRA warning.  Since file already exists - it has to be less than EMAXPATH, I think */
			XERR_CHECK_RAISE( ((len + strlen(status_obj.filename)) < EMAXPATH), status, XTVFS_ERROR); 
			sprintf(full_name, "%s%s", status_obj.path, status_obj.filename);
		}

		XDEBUG_LOW_REPORT_3(0, " Full:%s path %s file_name: %s",full_name, status_obj.path,status_obj.filename );

		
        status = XTVFS_IsDir(full_name, &is_dir);
        if (XTVFS_SUCCEED == status)
        {
            if (is_dir == 1)
            {
                status = XtvfsGetDirSizeRecursive(full_name, &dir_size, CurrentDepth+1);
                XERR_GO(status == XTVFS_SUCCEED);

                XDEBUG_LOW_REPORT_4(0, " dir: %s %s full_name: %s is_dir: %d",full_name, XI64ToChar(&dir_size), full_name, is_dir);
                XI64Add(DirSize, DirSize, &dir_size);
            }
            else
            {
        		XDEBUG_LOW_REPORT_4(0,"file: %s %s full_name: %s is_dir: %d",status_obj.filename, XI64ToChar(&status_obj.fsize), full_name, is_dir);
        		/* Add the files size to the accumulate directory size DirSize */
        		XI64Add(DirSize,DirSize,&status_obj.fsize);
            }
        }
       	/* Get stats on the next file in the directory */
        XDEBUG_LOW_REPORT_1(0, "Cumulative DirSize: %s", XI64ToChar(DirSize));
		status = XTVFS_GNext(&status_obj);
	}
    /* Free resources used by XTVFS_GFirst amd XTVFS_GNext */
	status = XTVFS_GDone(&status_obj);
	if (status) {
		XDBG_Printf("XTVFS::XTVFS_GetDirSize :  XTVFS_GDone failed \n");
	}
    
	status = XTVFS_SUCCEED; 
XDEBUG_EXIT_POINT
	XDEBUG_LOW_REPORT_2(0u,"status=0x%x,DirSize=%s",status,XI64ToChar(DirSize));
	set_errno(status);
	return status;
}
/*===========================================================================*/

XTVFSSTATUS XTVFS_DelDir(char *DirectoryPath)
{
	return XTVFS_RmDir(DirectoryPath);
}
/*===========================================================================*/

/*---------------------------------------------------------------------------*/
static XTVFSSTATUS XtvfsVerifyStatusObject(xtvfsStatusObject *statobj)
/*!<
  \Description: Verify that statobj returned by XTVFS_GFirst or XTVFS_GNext
   \Parameters:  
      \- statobj : in, Pointer to file status object   
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	DSTAT	*pdstat;
	#ifdef ENABLE_LP64_SUPPORT
	if(!statobj || ((uintptr_t)statobj & 3))
	#else
	if(!statobj || ((int)statobj & 3))
	#endif	
	{	/* wrong alignment */
		return XTVFS_E_ARGUMENT;
	}
	pdstat = (DSTAT*)statobj;
	if((VerifyDrobj((DROBJ*)(pdstat->pobj)) && VerifyDrobj((DROBJ*)(pdstat->pmom)))) {
		return XTVFS_SUCCEED;
	}
	return XTVFS_E_ARGUMENT;
}
/*---------------------------------------------------------------------------*/












