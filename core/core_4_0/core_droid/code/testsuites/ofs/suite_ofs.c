/****************************Copyright (c) 2010  : NDS*************************
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*******************************************************************************
*
*  Project Name        : Core-DROID
*  Task/Module Name    : OFS testcases
*  File Name           : suite_ofs.c
*  Author              : Sandesh R
*  Originated          : 19/09/2011
*
*  Description         : Gets the test case id and calls the corresponding
*                        testcase.
*
******************************************************************************/

/* General includes */
#include "type.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "coredbg.h"

/* Intramodule includes */
#include "ofs_testcase.h"
#include "testsuite.h"


/* MACRO DECLARATIONS */
/* none */

/* ENUMS DECLERATIONS */
/* none */


/* STRUCTURE & UNION DECLERATIONS */
/* none */


/* STATIC VARIABLE DECLERATIONS */
/* none */


/* GLOBAL VARIABLE DECLERATIONS */
/* none */


/* STATIC FUNCTION DECLERATIONS */
/* none */


/* GLOBAL FUNCTION IMPLEMENTATIONS */
/* none */

extern void Test_OFS_Callback(ULONG event, void *payload, UBYTE payload_size);

/*******************************************************************************
*
*  Function Name   : TestSuite_Ofs()
*
*  Description     : This function gets the testcase id and calls the
*                    corresponding testcase
*
*  Parameters      : [IN] ULONG testcase_id, gives testcase id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS TestSuite_Ofs(ULONG testcase_id)
{
    STATUS status = NOT_OK;
    USHORT indx  = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "TestSuite_Ofs",
    "--------------------ENTRY--------------------, testcase_id=[%u]",
    testcase_id));

    sleep(5);
    if (NOT_OK == (status = APIOfsRegisterClient(Test_OFS_Callback)))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "TestSuite_Ofs", "---------------------EXIT--------------------, status=[%u]",
            status));
        return(status);
    }

    /* To get the array index values from the passed testcase id */
    indx = (testcase_id % OFS_TESTCASE_001);

    switch(testcase_id)
    {
        case OFS_TESTCASE_001:
        case OFS_TESTCASE_002:
        case OFS_TESTCASE_003:
        case OFS_TESTCASE_004:
        {
            /* Test case for the Creation of Object */
            status = OFS_001_ObjCreateForDiffSchemesAndModes(indx);
        }
        break;

        case OFS_TESTCASE_005:
        case OFS_TESTCASE_006:
        {
            /* Test case for the Creation of Object in RDONLY mode */
            status = OFS_005_ObjOpenInRDOnlyForDiffSchemes(indx);
        }
        break;

        case OFS_TESTCASE_007:
        case OFS_TESTCASE_008:
        {
            /* Test case for the Object Read & Write in RDWR mode */
            status = OFS_007_ObjReadWriteInRDWRForDiffSchemes(indx);
        }
        break;

        case OFS_TESTCASE_009:
        case OFS_TESTCASE_010:
        {
            /* Test case for the Object Read & Write in WRONLY mode */
            status = OFS_009_ObjReadWriteInWRONLYForDiffSchemes(indx);
        }
        break;

        case OFS_TESTCASE_011:
        case OFS_TESTCASE_012:
        {
            /* Test case for the Object Read & Write in RDONLY mode */
            status = OFS_011_ObjReadInRDONLYForDiffSchemes(indx);
        }
        break;

        case OFS_TESTCASE_013:
        case OFS_TESTCASE_014:
        {
            /* Test case for the Open Non Existing Object */
            status = OFS_013_ObjWriteInRDOnlyForDiffSchemes(indx);
        }
        break;

        case OFS_TESTCASE_015:
        case OFS_TESTCASE_016:
        {
            /* Test case for the Opening of object which is already open */
            status = OFS_015_OpenObjWhichIsOpenForDiffSchemes(indx);
        }
        break;

        case OFS_TESTCASE_017:
        {
            /* Test case for the Opening maximum ffs files*/
            status = OFS_017_OpenMaxFFSFiles(indx);
        }
        break;

        case OFS_TESTCASE_018:
        {
            /* Test case for the Opening maximum bfs files */
            status = OFS_018_OpenMaxBFSFiles(indx);
        }
        break;


        case OFS_TESTCASE_019:
        case OFS_TESTCASE_020:
        {
            /* Test case for the Open Object With name as NULL */
            status = OFS_019_OpenObjectbyPassingNullParameter(indx);
        }
        break;

        case OFS_TESTCASE_021:
        {
            /* Test case for the Read Object Before Writing for FFS*/
            status = OFS_021_ReadObjBeforeWritingForFFS(indx);
        }
        break;


        case OFS_TESTCASE_022:
        {
            /* Test case for the Read Object Before Writing for FFS*/
            status = OFS_022_ReadObjBeforeWritingForBFS(indx);
        }
        break;

        case OFS_TESTCASE_023:
        case OFS_TESTCASE_024:
        {
            /* Test case to write data with offset less than object size */
            status = OFS_023_WriteLengthFromOffsetWithInObjSizeForDiffSchemes(indx);
        }
        break;

        case OFS_TESTCASE_025:
        {
            /* Test case to write data with offset greater than object size*/
            status = OFS_025_WriteLengthFromOffsetExceedingObjSizeForFFS(indx);
        }
        break;

        case OFS_TESTCASE_026:
        {
            /* Test case to write data with offset greater than object size*/
            status = OFS_026_WriteLengthFromOffsetExceedingObjSizeForBFS(indx);
        }
        break;

        case OFS_TESTCASE_027:
        case OFS_TESTCASE_028:
        {
            /* Test case for writing data on a non existing or deleted file*/
            status = OFS_027_WriteNonExistingFileForDiffSchemes(indx);
        }
        break;

        case OFS_TESTCASE_029:
        {
            /* Test case for deleting  a non existing or deleted FFS file*/
            status = OFS_029_DeleteNonExistingFileForFFS(indx);
        }
        break;

        case OFS_TESTCASE_030:
        {
            /* Test case for deleting  a non existing or deleted BFS file*/
            status = OFS_030_DeleteNonExistingFileForBFS(indx);
        }
        break;

        case OFS_TESTCASE_031:
        case OFS_TESTCASE_032:
        {
            /* Test case for deleting  a non existing or deleted file*/
            status = OFS_031_ReadNonExistingFileForDiffSchemes(indx);
        }
        break;

        case OFS_TESTCASE_033:
        {
            /* Test case for deleting  a file with filename as NULL*/
            status = OFS_033_DeleteFileNameNull(indx);
        }
        break;

        case OFS_TESTCASE_034:
        case OFS_TESTCASE_035:
        {
            /* Test case for opening a object with filename exceeding maximum characters*/
            status = OFS_034_FilenameExceedsMaximumCharactersForDiffSchemes(indx);
        }
        break;

        case OFS_TESTCASE_036:
        case OFS_TESTCASE_037:
        {
            /* Test case for getting object attributes of a existing file*/
            status = OFS_036_FileInfoExistingFileForDiffSchemes(indx);
        }
        break;

        case OFS_TESTCASE_038:
        case OFS_TESTCASE_039:
        {
            /* Test case for getting object attributes of a deleted  file */
            status = OFS_038_FileInfoDeletedFileForDiffSchemes(indx);
        }
        break;

        case OFS_TESTCASE_040:
        case OFS_TESTCASE_041:
        {
            /* Test case for creating a object of FileSize 256MB */
            status = OFS_040_Create_FileSize256MBForDiffSchemes(indx);
        }
        break;

        case OFS_TESTCASE_042:
        {
            /* Test case for opening a Non existance object */
            status = OFS_042_OpenNonExistenceObj(indx);
        }
        break;

        case OFS_TESTCASE_043:
        {
            /* Test case for writing on a file with offset calue greater than the object size for FFS */
            status = OFS_043_WriteWithOffsetValueGreaterThanObjectSizeForFSS(indx);
        }
        break;

        case OFS_TESTCASE_044:
        {
            /* Test case for writing on a file with offset calue greater than the object size for BFS */
            status = OFS_044_WriteWithOffsetValueGreaterThanObjectSizeForBFS(indx);
        }
        break;


        case OFS_TESTCASE_045:
        {
            /* Test case for deleting a object without closing an object for FFS */
            status = OFS_045_DeleteObjBeforeCloseForFFS(indx);
        }
        break;

        case OFS_TESTCASE_046:
        {
            /* Test case for deleting a object without closing an object for BFS */
            status = OFS_046_DeleteObjBeforeCloseForBFS(indx);
        }
        break;

        case OFS_TESTCASE_047:
        case OFS_TESTCASE_048:
        {
            /* Test case for creating an object in Invalid modes(R & R+)*/
            status = OFS_047_CreateObjInvalidModesForFFS(indx);
        }
        break;

        case OFS_TESTCASE_049:
        case OFS_TESTCASE_050:
        {
            /* Test case for creating an object in Invalid modes(R & R+)*/
            status = OFS_049_CreateObjInvalidModesForBFS(indx);
        }
        break;

        case OFS_TESTCASE_051:
        {
            /* Test case for creating an object in without passing mode for FFS*/
            status = OFS_051_CreateObjWithoutPassingModeForFFS(indx);       
        }
        break;

		case OFS_TESTCASE_052:
        {
            /* Test case for creating an object in without passing mode for BFS*/
            status = OFS_052_CreateObjWithoutPassingModeForBFS(indx);       
        }
        break;

        case OFS_TESTCASE_053:
        {
            /* Test case for deleting a object without before closing an object*/
            status = OFS_053_CreateObjwithoutFilename(indx);
        }
        break;

        case OFS_TESTCASE_054:
        {
            /* Test case for creating an object with an existing file name for FFS*/
            status = OFS_054_CreateObjwithExistingFilenameForFFS(indx);
        }
        break;

        case OFS_TESTCASE_055:
        {
            /* Test case for creating an object with an existing file name for BFS*/
            status = OFS_055_CreateObjwithExistingFilenameForBFS(indx);
        }
        break;

        case OFS_TESTCASE_056:
        case OFS_TESTCASE_057:
        {
            /* Test case for performing read operation after coming out of standby*/
            status = OFS_056_ReadAfterStandbyForDiffSchemes(indx);
        }
        break;

        case OFS_TESTCASE_058:
        case OFS_TESTCASE_059:
        {
            /* Test case for performing read write operations in standby mode*/
            status = OFS_058_ReadWriteInStandbyForDiffSchemes(indx);
        }
        break;

        case OFS_TESTCASE_060:
        case OFS_TESTCASE_061:
        {
            /* Test case for performing read operation after reopening the file*/
            status = OFS_060_ReadAfterReopeningObjForDiffschemes(indx);
        }
        break;


        case OFS_TESTCASE_062:
        {
                status = OFS_062_OpenStreamingDataForHTTPScheme(indx);
        }
        break;
        case OFS_TESTCASE_063:
        {
                status = OFS_063_OpenPosterDataForHTTPScheme(indx);
        }
        break;
        case OFS_TESTCASE_064:
        {
                status = OFS_064_OpenexStreamingDataForHTTPScheme(indx);
        }
        break;
        case OFS_TESTCASE_065:
        {
                status = OFS_065_OpenexPosterDataForHTTPScheme(indx);
        }
        break;
        case OFS_TESTCASE_066:
        {
                status = OFS_066_GetContentLengthForHTTPScheme(indx);
        }
        break;
        case OFS_TESTCASE_067:
        {
                status = OFS_067_ReadDataPosterDataForHTTPScheme(indx);
        }
        break;
        case OFS_TESTCASE_068:
        {
                status = OFS_068_ReadStreamingDataForHTTPScheme(indx);
        }
        break;
        case OFS_TESTCASE_069:
        {
                status = OFS_069_AutoRedirectionPosterForHTTPScheme(indx);
        }
        break;
        case OFS_TESTCASE_070:
        {
                status = OFS_070_AutoRedirectionStreamingForHTTPScheme(indx);
        }
        break;
        case OFS_TESTCASE_071:
        {
                status = OFS_071_OFS_CachingForHTTPScheme(indx);
        }
        break;
        case OFS_TESTCASE_072:
        {
                status = OFS_072_OFS_CachingNegativeForHTTPScheme(indx);
        }
        break;
        case OFS_TESTCASE_073:
        {
                status = OFS_073_OFS_PersistanceConnStreamingForHTTPScheme(indx);
        }
        case OFS_TESTCASE_074:
        {
                status = OFS_074_PersistanceConnPosterForHTTPScheme(indx);
        }
        break;
        case OFS_TESTCASE_075:
        {
                status = OFS_075_DownLoadPriorityForHTTPScheme(indx);
        }
        break;
        case OFS_TESTCASE_076:
        {
                status = OFS_076_NetworkErrorForHTTPScheme(indx);
        }
        break;
        case OFS_TESTCASE_077:
        {
                status = OFS_077_HTTP404ErrorForHTTPScheme(indx);
        }
        break;
        case OFS_TESTCASE_078:
        {
                status = OFS_078_HTTPErrorRespRequiredForHTTPScheme(indx);
        }
        break;
        case OFS_TESTCASE_079:
        {
                status = OFS_079_HTTPChunkResponsePosterForHTTPScheme(indx);
        }
        break;
        case OFS_TESTCASE_080:
        {
                status = OFS_080_HTTPChunkResponseStreamingForHTTPScheme(indx);
        }
        break;
        case OFS_TESTCASE_081:
        {
                status = OFS_081_ObjectAcquisitionTimeOutForHTTPScheme(indx);
        }
        break;
        case OFS_TESTCASE_082:
        {
                status = OFS_082_HTTPAuthenticationForHTTPScheme(indx);
        }
        break;


        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "TestSuite_Ofs", "!!!!!! INVALID TESTCASE ID, testcase=[%d]",
            testcase_id));
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "TestSuite_Ofs", "---------------------EXIT--------------------, status=[%u]",
    status));

    return(status);
}

/* STATIC FUNCTION IMPLEMENTATIONS */
/* none */

