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
#include "test_auxiliaries.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("RmDirFileTest.c", XFS)
#define FILE_CEMETERY_NAME "\\OPENEDFI.LES"       /* Directory, Deleted opened files moved to */


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
int RmDirTest(void);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
static void OpenDelete(char* name, xtvfsMode mode )
{
	XTVFSSTATUS		stat = 0;
	char			deleted_file[32];
 	xtvfsFile 		handle;
	char            *file_name;
	Nboolean		b_dir;
	xtvfsStatusObject statobj;

	stat = XTVFS_Open(name, mode, 0, &handle);	
	assert (!stat);
	stat = XTVFS_Delete(name);
	assert (!stat);
	stat = XFS_IsDir(name, &b_dir);
	assert (stat);
	file_name = strrchr(name, '\\') + 1;
	if(file_name == 1){
		file_name = name;
	} 
	strcpy(deleted_file, FILE_CEMETERY_NAME);
	strcat(deleted_file, "\\");
	strcat(deleted_file, file_name);
	file_name = strrchr(deleted_file, '.');
	if(file_name != 0){
		*file_name = 0;
	} 
	strcat(deleted_file, ".*");
	stat = XTVFS_GFirst(&statobj, deleted_file);
	assert (!stat); 
	XTVFS_GDone(&statobj);
}


/*===========================================================================*/
/**
 @brief  Check cemetary function after power failure (simulate with disk unmount). 
 @return  Always 1
 @ingroup Power_Failure_Tests
*/
int RmOpenedFilePowerFailureTest(void)
{
	XTVFSSTATUS		stat = 0;
	char			name[2] = "A";
	char			names[] = "S.STR";
	char			namesa[] = "A\\STREAM.STR";
	char			namef[] = "A\\F";
	Nboolean		b_dir;
	int				i, j;
	xtvfsStatusObject statobj;
	xtvfsMode 		mode;

	XDBG_Printf("\nXTVFS_TestApp : PowerFailureFileDeleteTest started ");

	mode = XFS_MODE_CREATE | XFS_MODE_WR_ONLY;
	stat = XTVFS_MkDir(name);
	OpenDelete(namef, mode);
	mode |= XFS_MODE_VFS;
	OpenDelete(names, mode);
	OpenDelete(namesa, mode);

	stat = UnmountInternalDisc ("A:", 0);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_Mount ("A:");
	XDEBUG_ASSERT(!stat);
	
	stat = XFS_IsDir(name, &b_dir);
	assert (!stat);
	
	stat = XTVFS_GFirst(&statobj, FILE_CEMETERY_NAME "\\*");
	if (!stat){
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
	
    XDBG_Printf("\nXTVFS_TestApp : RmDirFileTest finished ");
	return 1;
}


