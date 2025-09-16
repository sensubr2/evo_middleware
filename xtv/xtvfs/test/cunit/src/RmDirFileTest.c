/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: RmDirTest.c $    $Revision: 3 $
  VSS last change:    $Author: Szak $    $Date: 10/22/03 9:57 $    $Modtime: 10/21/03 13:06 $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <assert.h>

/* project include files */
#include "xtvfsapi.h"
#include "TestXtvfs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("RmDirFileTest.c", XFS)
#define FILE_CEMETERY_NAME "\\OPENEDFI.LES"       /* Directory, Deleted opened files moved to */
#ifndef TRUE
#define TRUE  1
#define FALSE 0
#endif

/*===========================================================================*/
/**
 @brief  Testing the XTVFS_RmDir to delete file as well.
 @return  Always 1
 @ingroup General_Tests
*/
int RmDirFileTest(void)
{
	XTVFSSTATUS		stat = 0;
	xtvfsFile 		handle[2][10];
	char			name[2] = "A";
	char			nameb[] = "A\\B";
	char			namef[] = "A\\F";
	char			namep[] = "A:\\A\\P";
	char			names[] = "A\\STREAM.STR";
	char*			files[] = {nameb, namef, namep, names, 0};
	char			*file, *file_name;
	char			deleted_file[32];
	Nboolean		b_dir;
	int				i, j;
	xtvfsStatusObject statobj;
	xtvfsMode 		mode;
	int				context;
	int 			should_ignore_hidden_files;

	XDBG_Printf("\nXTVFS_TestApp : RmDirTest started ");

	stat = XTVFS_RmDir(name);
	stat = XTVFS_MkDir(name);
	assert(!stat);

	stat = XTVFS_RmDir(name);
	assert (!stat);

	stat = XFS_IsDir(name, &b_dir);
	assert (stat);

	stat = XTVFS_MkDir(name);
	assert(!stat);

	stat = XTVFS_MkDir(nameb);
	assert(!stat);

	stat = XTVFS_RmDir(name);
	assert (!stat);

	stat = XFS_IsDir(name, &b_dir);
	assert (stat);

	stat = XTVFS_MkDir(name);
	assert(!stat);

	mode = XFS_MODE_CREATE | XFS_MODE_WR_ONLY;
	stat = XTVFS_Open(namef, mode, 0, &handle[0][0]);
	assert(!stat);
	stat = XTVFS_Close(handle[0][0]);
	stat = XTVFS_RmDir(name);
	assert (!stat);
	stat = XFS_IsDir(name, &b_dir);
	assert (stat);
#ifndef FUSION
	for(j = 0; files[j]; j++){
		file = files[j];
		strcpy(deleted_file, FILE_CEMETERY_NAME);
		strcat(deleted_file, "\\");
		if(file == names){
			mode |= XFS_MODE_VFS;
			strcat(deleted_file, "STREAM.*");
		} else {
			file_name = strrchr(file, '\\') + 1;
			if(file_name == 1){
				file_name = file;
			} 
			strcat(deleted_file, file_name);
			strcat(deleted_file,".*");
		}
		for(i = 0; i < 2; i++){ 
			/* 	create directory */
			stat = XTVFS_MkDir(name);
			assert(!stat);	
			/*	open file in it */
			stat = XTVFS_Open(file, mode, 0, &handle[i][j]);
			assert(!stat);
			/* delete the file */
			stat = XTVFS_Delete(file);
			assert(!stat);
			stat = XTVFS_GFirst(&statobj, file);
			assert(stat);
			/* XTVFS_GFirst skeep hidden files and dirs and thus does not return the deleted_file */
			stat = XTVFS_GFirst(&statobj, deleted_file);
			assert(stat);
			/* pc_gfirst is an internal function and we call it just to get deleted_file which is hidden */
			should_ignore_hidden_files = FALSE;
			stat = pc_gfirst(&statobj, deleted_file, context, should_ignore_hidden_files);
			assert(!stat);
			XTVFS_GDone(&statobj);
			/* remove the directory */
			stat = XTVFS_RmDir(name);
			assert (!stat);
			stat = XFS_IsDir(name, &b_dir);
			assert (stat);
		}
	}
	for(j--; j >= 0; j--){
		for(i = 0; i < 2; i++){ 
			stat = XTVFS_Close(handle[i][j]);
			assert (!stat);
		}
	}
	
	stat = XTVFS_GFirst(&statobj, FILE_CEMETERY_NAME "\\*");
	if(!stat){
		for (i = 0; (i < 3); i++){
			stat = XTVFS_GNext(&statobj);
			if(stat){
				break;
			}
			assert(statobj.filename[0] == '.');
		}
		assert(stat);
		XTVFS_GDone(&statobj);
	}

#endif /* FUSION */
	
    XDBG_Printf("\nXTVFS_TestApp : RmDirFileTest finished ");
	return 1;
}


