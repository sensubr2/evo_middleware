/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: GetDirSizeRecursiveTest.c $    $Revision: 1 $
  VSS last change:    $Author: Anonymous $    $Date: 1/01/01 17:42 $    

\*****************************************************************************/

/*!
\feature Xtvfs_tests
\testtopic Test XTVFS_GetDirSizeRecursive API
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
#include "xtvfs_xdebug.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("GetDirSizeRecursiveTest.c",XFS) 

#define L1 "a:\\L1"
#define L1SLASH "a:\\L1\\"
#define L11 "a:\\L1\\L11"
#define L12 "a:\\L1\\L12"
#define L13 "a:\\L1\\L13"
#define L14 "a:\\L1\\L14"
#define L15 "a:\\L1\\L15"
#define L16 "a:\\L1\\L16"
#define L17 "a:\\L1\\L17"
#define L18 "a:\\L1\\L18"
#define L19 "a:\\L1\\L19"
#define L2 "a:\\L1\\L2"
#define L3 "a:\\L1\\L2\\L3"
#define L4 "a:\\L1\\L2\\L3\\L4"
#define L5 "a:\\L1\\L2\\L3\\L4\\L5"
#define L6 "a:\\L1\\L2\\L3\\L4\\L5\\L6"
#define L7 "a:\\L1\\L2\\L3\\L4\\L5\\L6\\L7"
#define L8 "a:\\L1\\L2\\L3\\L4\\L5\\L6\\L7\\L8"
#define L71 "a:\\L1\\L2\\L3\\L4\\L5\\L6\\L71"


#define STREAM_TWO_CLUSTERS_IN_BYTES 3080192
#define EXTENT_FILE_SIZE        16
#define DIRECTORY_SIZE           (STREAM_TWO_CLUSTERS_IN_BYTES * 10 + EXTENT_FILE_SIZE)


/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static XTVFSSTATUS create30MBFile(char * path, unsigned int num);
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

/*!
\testscenario GetDirSizeRecursiveTest
Description: Used for test GetDirSizeRecursiveTest API
Note: Always 1
*/
int GetDirSizeRecursiveTest(void)
{ 
    
    XDEBUG_DEFINE_FUNC(GetDirSizeRecursiveTest)
    
    XTVFSSTATUS     status;
    XI64 size;
    long size_bytes_high;
    long size_bytes_low;

    
    status = XTVFS_MkDir(L1); 
    CU_ASSERT(status == XTVFS_SUCCEED);
    status = create30MBFile(L1,1);
    CU_ASSERT(status == XTVFS_SUCCEED);
    status = XTVFS_GetDirSizeRecursive(L1, &size);
    CU_ASSERT(status == XTVFS_SUCCEED);
    // Commented until MSCQ1598198 is fixed
    //XDEBUG_LOW_REPORT_2(0u, "GetDirSizeRecursiveTest %s dirsize: %s", L1, XI64ToChar(&size));
    XDBG_Printf("GetDirSizeRecursiveTest %d %s dirsize: %s", __LINE__, L1, XI64ToChar(&size));
    XI64GetLong(&size, &size_bytes_high, &size_bytes_low);
    CU_ASSERT(size_bytes_low == DIRECTORY_SIZE);

    status = XTVFS_GetDirSizeRecursive(L1SLASH, &size);
    CU_ASSERT(status == XTVFS_SUCCEED);
    // Commented until MSCQ1598198 is fixed
    //XDEBUG_LOW_REPORT_2(0u, "GetDirSizeRecursiveTest %s dirsize: %s", L1, XI64ToChar(&size));
    XDBG_Printf("GetDirSizeRecursiveTest %d %s dirsize: %s", __LINE__, L1, XI64ToChar(&size));
    XI64GetLong(&size, &size_bytes_high, &size_bytes_low);
    CU_ASSERT(size_bytes_low == DIRECTORY_SIZE);

    
    status = XTVFS_MkDir(L11); 
    status = XTVFS_MkDir(L12); 
    status = XTVFS_MkDir(L13); 
    status = XTVFS_MkDir(L14); 
    status = XTVFS_MkDir(L15); 
    status = XTVFS_MkDir(L16); 
    status = XTVFS_MkDir(L17); 
    status = XTVFS_MkDir(L18); 
    status = XTVFS_MkDir(L19); 

    status = XTVFS_GetDirSizeRecursive(L1, &size);
    CU_ASSERT(status == XTVFS_SUCCEED);
    // Commented until MSCQ1598198 is fixed
    //XDEBUG_LOW_REPORT_2(0u, "GetDirSizeRecursiveTest %s dirsize: %s", L1, XI64ToChar(&size));
    XDBG_Printf("GetDirSizeRecursiveTest %d %s dirsize: %s", __LINE__, L1, XI64ToChar(&size));
    XI64GetLong(&size, &size_bytes_high, &size_bytes_low);
    CU_ASSERT(size_bytes_low == DIRECTORY_SIZE)
    
    status = XTVFS_MkDir(L2); 
    CU_ASSERT(status == XTVFS_SUCCEED);
    status = create30MBFile(L2,2);
    CU_ASSERT(status == XTVFS_SUCCEED);
    status = XTVFS_GetDirSizeRecursive(L1, &size);
    CU_ASSERT(status == XTVFS_SUCCEED);
    //XDEBUG_LOW_REPORT_2(0u, "GetDirSizeRecursiveTest %s dirsize: %s", L1, XI64ToChar(&size));
    XDBG_Printf("GetDirSizeRecursiveTest %d %s dirsize: %s", __LINE__, L1, XI64ToChar(&size));
    XI64GetLong(&size, &size_bytes_high, &size_bytes_low);
    CU_ASSERT(size_bytes_low == DIRECTORY_SIZE*2);
    
    status = XTVFS_MkDir(L3); 
    CU_ASSERT(status == XTVFS_SUCCEED);
    status = create30MBFile(L3,3);
    CU_ASSERT(status == XTVFS_SUCCEED);
    status = XTVFS_GetDirSizeRecursive(L1, &size);
    CU_ASSERT(status == XTVFS_SUCCEED);
    //XDEBUG_LOW_REPORT_2(0u, "GetDirSizeRecursiveTest %s dirsize: %s", L1, XI64ToChar(&size));
    XDBG_Printf("GetDirSizeRecursiveTest %d %s dirsize: %s", __LINE__, L1, XI64ToChar(&size));
    XI64GetLong(&size, &size_bytes_high, &size_bytes_low);
    CU_ASSERT(size_bytes_low == DIRECTORY_SIZE*3);
    
    status = XTVFS_MkDir(L4); 
    CU_ASSERT(status == XTVFS_SUCCEED);
    status = create30MBFile(L4,4);
    CU_ASSERT(status == XTVFS_SUCCEED);
    status = XTVFS_GetDirSizeRecursive(L1, &size);
    CU_ASSERT(status == XTVFS_SUCCEED);
    //XDEBUG_LOW_REPORT_2(0u, "GetDirSizeRecursiveTest %s dirsize: %s", L1, XI64ToChar(&size));
    XDBG_Printf("GetDirSizeRecursiveTest %d %s dirsize: %s", __LINE__, L1, XI64ToChar(&size));
    XI64GetLong(&size, &size_bytes_high, &size_bytes_low);
    CU_ASSERT(size_bytes_low == DIRECTORY_SIZE*4);
    
    status = XTVFS_MkDir(L5); 
    CU_ASSERT(status == XTVFS_SUCCEED);
    status = create30MBFile(L5,5);
    CU_ASSERT(status == XTVFS_SUCCEED);
    status = XTVFS_GetDirSizeRecursive(L1, &size);
    CU_ASSERT(status == XTVFS_SUCCEED);
    //XDEBUG_LOW_REPORT_2(0u, "GetDirSizeRecursiveTest %s dirsize: %s", L1, XI64ToChar(&size));
    XDBG_Printf("GetDirSizeRecursiveTest %d %s dirsize: %s", __LINE__, L1, XI64ToChar(&size));
    XI64GetLong(&size, &size_bytes_high, &size_bytes_low);
    CU_ASSERT(size_bytes_low == DIRECTORY_SIZE*5);
    
    status = XTVFS_MkDir(L6); 
    CU_ASSERT(status == XTVFS_SUCCEED);
    status = create30MBFile(L6,6);
    CU_ASSERT(status == XTVFS_SUCCEED);
    status = XTVFS_GetDirSizeRecursive(L1, &size);
    CU_ASSERT(status == XTVFS_SUCCEED);
    //XDEBUG_LOW_REPORT_2(0u, "GetDirSizeRecursiveTest %s dirsize: %s", L1, XI64ToChar(&size));
    XDBG_Printf("GetDirSizeRecursiveTest %d %s dirsize: %s", __LINE__, L1, XI64ToChar(&size));
    XI64GetLong(&size, &size_bytes_high, &size_bytes_low);
    CU_ASSERT(size_bytes_low == DIRECTORY_SIZE*6);
    
    status = XTVFS_MkDir(L7); 
    CU_ASSERT(status == XTVFS_SUCCEED);
    status = create30MBFile(L7,7);
    CU_ASSERT(status == XTVFS_SUCCEED);
    status = XTVFS_GetDirSizeRecursive(L1, &size);
    CU_ASSERT(status == XTVFS_SUCCEED);
    //XDEBUG_LOW_REPORT_2(0u, "GetDirSizeRecursiveTest %s dirsize: %s", L1, XI64ToChar(&size));
    XDBG_Printf("GetDirSizeRecursiveTest %d %s dirsize: %s", __LINE__, L1, XI64ToChar(&size));
    XI64GetLong(&size, &size_bytes_high, &size_bytes_low);
    CU_ASSERT(size_bytes_low == DIRECTORY_SIZE*7);
    
    status = XTVFS_MkDir(L8); 
    CU_ASSERT(status == XTVFS_SUCCEED);
    status = create30MBFile(L8,8);
    CU_ASSERT(status == XTVFS_SUCCEED);
    status = XTVFS_GetDirSizeRecursive(L1, &size);
    CU_ASSERT(status != XTVFS_SUCCEED);
    //XDEBUG_ERROR_2(0u, "GetDirSizeRecursiveTest %s dirsize: %s", L1, XI64ToChar(&size));
    XDBG_Printf("GetDirSizeRecursiveTest %d %s dirsize: %s", __LINE__, L1, XI64ToChar(&size));
    XI64GetLong(&size, &size_bytes_high, &size_bytes_low);
    CU_ASSERT(size_bytes_low == 0);
    
    return 1;   
}

static XTVFSSTATUS create30MBFile(char * path, unsigned int num)
{
    char filename[100] ;
    XTVFSSTATUS stat ; 
    xtvfsFile handle ; 
    XI64 size ; 
    LBA lba ; 
    long high ; 
    unsigned long low ; 
    unsigned int i ; 

    sprintf(filename,"%s\\E%u.STR",path, num) ; 
    stat = XTVFS_Open(filename, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, 0, &handle);
    CU_ASSERT(XTVFS_SUCCEED == stat) ; 
    high = 0 ; 
    low = STREAM_TWO_CLUSTERS_IN_BYTES ; 
    XI64SetLong(&size, high, low) ; 
    for (i=0; i < 10; ++i) {
        stat = XTVFS_GetFreeContiguousBlocks(handle, &size ,&lba, (XTVFSDMACB) -1) ; 
        CU_ASSERT(XTVFS_SUCCEED == stat) ; 
    }

    stat = XTVFS_Close(handle); 
    CU_ASSERT(XTVFS_SUCCEED == stat) ; 
    
    return stat ;
    
}

