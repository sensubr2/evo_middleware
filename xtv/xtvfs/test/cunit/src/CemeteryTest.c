/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: CemeteryTest.c $    $Revision: 1 $
  VSS last change:    $Author: Anonymous $    $Date: 1/01/01 17:42 $    

\*****************************************************************************/

/*!
 feature Xtvfs_tests
 testtopic General
*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>
#else
#include "CUnit.h"
#include "Automated.h"
#endif

/* project include files */
#include "xtvfsapi.h"
#include "xtvtypes.h"
#include "TestXtvfs.h"
#include "xtvdisk.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************\
  \Constants
\*****************************************************************************/
const static char cemetery_dir_name_fullpath[] = "A:\\OPENEDFI.LES";
const static char cemetery_dir_name[] = "OPENEDFI.LES";
const static char private_dir_name1[] = "A:\\private.dir";
const static char	private_file_name_fullpath1[] =  "A:\\private.dir\\OPENEDFI.LES";	
const static char private_file_name2[] = "A:\\OPENEDF.ILE"; /* A name similar to the cemetery dir*/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static int relevant_file_found = 0;
static char tmpName[512];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static void verifyCemeteryIsHiddenByApi(void);
static int  noHiddenFileEnumcb(char *path,xtvfsStatusObject *statobj);
static void ensureCemeteryDirIsHidden(void);
static int findFile1Enumcb(char *path,xtvfsStatusObject *statobj);
static int findFile2Enumcb(char *path,xtvfsStatusObject *statobj);
static void  ensureFileIsNotHidden(char *file_path, XTVENUMCB pxtvenumcb);
static void ensureOtherFilesAreNotHidden(void);

static void deleteTheCemetery(void);
static void createTheCemetery(void);
static void deleteOpenedStreamFile(void);
static void deleteOpenedDataFile(void);
static void deleteCemeteryAndVerifyError(void);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

/*!
  @brief Check cemetery issues. Cemetery is the directory of the files that have been deleted while they are opened.
These files moved to the cemetery upon delete and permanently removed upon close.
The test checks that the cemetery is hidden and cannot be accessed via the api (by XTVFS_GFirst, XTVFS_GNext, XTVFS_Enumerate).
The tests also checks that if the cemetery does not exist, deletion of opened file - fail.
  @return Always 1
  @ingroup General_Tests
*/
int CemeteryTest(void)
{
	/* Verify the API functions skeep the hidden cemetery but return unhidden files or directory*/
	verifyCemeteryIsHiddenByApi();

	/* Delete the cemetry dir and ensure deltion of opened files fail */
	deleteCemeteryAndVerifyError();

	return 1 ; 
}

/*
\testscenario verifyCemeteryIsHiddenByApi
Description: Use the 3 api functions: XTVFS_GFirst, XTVFS_GNext, XTVFS_Enumerate
and ensure they don't return the cemetery dir (since it is an hidden dir) and do return other files and dirs
Note: Always 1
*/
static void verifyCemeteryIsHiddenByApi(void)
{
	ensureCemeteryDirIsHidden();
	ensureOtherFilesAreNotHidden();
}

static int noHiddenFileEnumcb(char *path,xtvfsStatusObject *statobj)
/*
  \Description: ensureDeletedFielsDirHidden call back function
  \Parameters:
	\- path     : in,  Pointer to file name+path string
	\- pstat    : in,  Pointer to xtvfsStatusObject structure associated with the file
  \Returns: status
\*---------------------------------------------------------------------------*/
{
	if(!strcmp(path, cemetery_dir_name)) {
		CU_ASSERT(0);
		return XTVFS_ERROR;
	}

	return XTVFS_SUCCEED;
}


/*
Ensure  XTVFS_GFirst, XTVFS_GNext and XTVFS_Enumerate does not return the cemetry
*/
static void ensureCemeteryDirIsHidden(void)
{
	XTVFSSTATUS stat ; 
	xtvfsStatusObject  statobj;

	/* First Ensure XTVFS_GFirst does not find it */
	stat = XTVFS_GFirst( &statobj, cemetery_dir_name_fullpath);
	CU_ASSERT(XTVFS_ERROR == stat) ; 
	
	/* Now ensure GNext does not find it */
	stat = XTVFS_GFirst( &statobj, "*");
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	
	while(!stat){
		CU_ASSERT(strcmp(statobj.filename, cemetery_dir_name));
		stat = XTVFS_GNext(&statobj);
	}
	stat = XTVFS_GDone(&statobj);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	/* Ensure XTVFS_Enumerate does not find it*/
	stat = XTVFS_Enumerate("A:",   XTVFS_MATCH_DIR | XTVFS_MATCH_FILES ,"*", 99, noHiddenFileEnumcb);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
}

static int findFile1Enumcb(char *path,xtvfsStatusObject *statobj)
/*
  \Description: findFile1Enumcb call back function. 
  print if find the file private_file_name_fullpath1 and retun XTVFS_SUCCEED.
  \Parameters:
	\- path     : in,  Pointer to file name+path string
	\- pstat    : in,  Pointer to xtvfsStatusObject structure associated with the file
  \Returns: status
\*---------------------------------------------------------------------------*/
{
	/* path came in upper case */
	strcpy (tmpName, private_file_name_fullpath1);
	pc_str2upper (tmpName, tmpName);
	
	if(!strcmp(path, tmpName)){
		relevant_file_found++;
	}
	return XTVFS_SUCCEED;
}

static int findFile2Enumcb(char *path,xtvfsStatusObject *statobj)
/*
  \Description: findFile2Enumcb call back function. 
  print if find the file private_file_name2 and retun XTVFS_SUCCEED.
  \Parameters:
	\- path     : in,  Pointer to file name+path string
	\- pstat    : in,  Pointer to xtvfsStatusObject structure associated with the file
  \Returns: status
\*---------------------------------------------------------------------------*/
{
	/* path came in upper case */
	strcpy (tmpName, private_file_name2);
	pc_str2upper (tmpName, tmpName);

	if(!strcmp(path, tmpName)){
		relevant_file_found++;
	}
	return XTVFS_SUCCEED;
}

/*
Ensure  XTVFS_GFirst and XTVFS_GNext return the unhidden given file or directory
*/
static void ensureFileIsNotHidden(char *file_path, XTVENUMCB pxtvenumcb)
{
	xtvfsStatusObject  statobj;
	XTVFSSTATUS        stat ; 
	int                file_been_found = 0;

	/* Now Ensure XTVFS_GFirst find it */
	stat = XTVFS_GFirst( &statobj, file_path);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	stat = XTVFS_GDone(&statobj);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 


	/* Now ensure GNext find it */
	stat = XTVFS_GFirst( &statobj, "*");
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	
	while(!stat){
		if(strcmp(statobj.filename, file_path)) {			
			file_been_found++;
		}
		stat = XTVFS_GNext(&statobj);
	}
	stat = XTVFS_GDone(&statobj);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	/* If we arrived here we didn't find the file */
	CU_ASSERT(file_been_found > 0);

	/* Ensure XTVFS_Enumerate does not find it*/
	relevant_file_found = 0;

	stat = XTVFS_Enumerate("A:",   XTVFS_MATCH_DIR | XTVFS_MATCH_FILES ,"*", 99, pxtvenumcb);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(relevant_file_found > 0);

}

/* 
Create new file under new dir, called "A:\\private.dir\\OPENEDFI.LES" and new file called "A:\\OPENEDF.ILE" 
and ensure XTVFS_GFirst and XTVFS_GNext return it.
*/
static void ensureOtherFilesAreNotHidden(void)
{
	XTVFSSTATUS stat ; 
	xtvfsFile handle1, handle2 ; 

	/*First create a file with the same name but under other dir*/
	stat = XTVFS_MkDir(private_dir_name1);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	/* Now create a file with the same name as OPENDIRFI.LES*/
	stat = XTVFS_Open(private_file_name_fullpath1, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE , 0, &handle1); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	/* Now Ensure XTVFS_GFirst abd GNext do find it */
	ensureFileIsNotHidden(private_file_name_fullpath1, findFile1Enumcb);

	/* clean */
	stat = XTVFS_Close(handle1) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	stat = XTVFS_Delete(private_file_name_fullpath1);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	stat = XTVFS_RmDir(private_dir_name1);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 


	/* Now create a file with similar name under root*/
	stat = XTVFS_Open(private_file_name2, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE , 0, &handle2); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	/* Now Ensure XTVFS_GFirst abd GNext do find it */
	ensureFileIsNotHidden(private_file_name2, findFile2Enumcb);

	/* clean */
	stat = XTVFS_Close(handle2) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	stat = XTVFS_Delete(private_file_name2);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

}



/*
\testscenario deleteCemeteryAndVerifyError
Description: Delete the cemetery dir (OPENEDFI.LES dir) 
and then try to delete opened file. The deletion should fail.
Check it for sttream file and for data file
Note: Always 1
*/
static void deleteCemeteryAndVerifyError(void)
{
	/* Delete the cemetery */
	deleteTheCemetery();	
	
	/* Ensure that deletion of opened files fail. */
	deleteOpenedStreamFile();
	deleteOpenedDataFile();

	/* clean */
	createTheCemetery();
}

static void deleteTheCemetery(void)
{
	XTVFSSTATUS stat ; 

	/* Delete the cemetery dir */
	stat = XTVFS_RmDir(cemetery_dir_name_fullpath);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	
}

static void createTheCemetery(void)
{
	XTVFSSTATUS   stat ; 
	unsigned char attrib;
	int           context;

	/* create the cemetery dir */
	stat = XTVFS_MkDir(cemetery_dir_name_fullpath);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	/* Mark the cemetery as hidden */		
	context = GetUserContext();
	pc_get_attributes(cemetery_dir_name_fullpath, &attrib, context);
	pc_set_attributes(cemetery_dir_name_fullpath, (XUCHAR)(attrib | AHIDDEN), context);
}

static void deleteOpenedStreamFile(void)
{
	XTVFSSTATUS stat ; 
	xtvfsFile handle1 ; 
	char	stream_name[] = "stream.str";

	
	stat = XTVFS_Open(stream_name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle1); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	
	/* Try to delete before close - shuould fail since the cemetery dir does not exist */
	stat = XTVFS_Delete(stream_name);
	CU_ASSERT(XTVFS_E_NOENT == stat) ; 
	
	stat = XTVFS_Close(handle1) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	/* clean */
	stat = XTVFS_Delete(stream_name);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

}

static void deleteOpenedDataFile(void)
{
	XTVFSSTATUS stat ; 
	xtvfsFile handle1 ; 
	char	dfile_name[] = "file.dat";
	
	stat = XTVFS_Open(dfile_name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_DFS, 0, &handle1); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	
	/* Try to delete before close - shuould fail since the cemetery dir does not exist */
	stat = XTVFS_Delete(dfile_name);
	CU_ASSERT(XTVFS_E_NOENT == stat) ; 
	
	stat = XTVFS_Close(handle1) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	/* clean */
	stat = XTVFS_Delete(dfile_name);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

}



