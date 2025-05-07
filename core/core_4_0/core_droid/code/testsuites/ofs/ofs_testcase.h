/****************************Copyright (c) 2010  : NDS********************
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
*************************************************************************
*
*  Project Name        : Core-DROID
*  Task/Module Name    : Ofs testcases
*  File Name           : Ofs_testcase.h
*  Author              : Sandesh R
*  Originated          : 10/05/2011
*
*  Description         : function prototype and macros defined
*
*
**************************************************************************/
#ifndef _OFS_TESTCASE_H_
#define _OFS_TESTCASE_H_

/* MACRO DECLARATIONS */
/* Test case ID for OFS Test cases. Test case ID starts from 21301 */
#define OFS_TESTCASE_001   (OFS_TESTCASE_ID_BASE + 1)  /* Testcase-ID 21501 */
#define OFS_TESTCASE_002   (OFS_TESTCASE_ID_BASE + 2)  /* Testcase-ID 21502 */
#define OFS_TESTCASE_003   (OFS_TESTCASE_ID_BASE + 3)  /* Testcase-ID 21503 */
#define OFS_TESTCASE_004   (OFS_TESTCASE_ID_BASE + 4)  /* Testcase-ID 21504 */
#define OFS_TESTCASE_005   (OFS_TESTCASE_ID_BASE + 5)  /* Testcase-ID 21505 */
#define OFS_TESTCASE_006   (OFS_TESTCASE_ID_BASE + 6)  /* Testcase-ID 21506 */
#define OFS_TESTCASE_007   (OFS_TESTCASE_ID_BASE + 7)  /* Testcase-ID 21507 */
#define OFS_TESTCASE_008   (OFS_TESTCASE_ID_BASE + 8)  /* Testcase-ID 21508 */
#define OFS_TESTCASE_009   (OFS_TESTCASE_ID_BASE + 9)  /* Testcase-ID 21509 */
#define OFS_TESTCASE_010   (OFS_TESTCASE_ID_BASE + 10) /* Testcase-ID 21510 */
#define OFS_TESTCASE_011   (OFS_TESTCASE_ID_BASE + 11) /* Testcase-ID 21511 */
#define OFS_TESTCASE_012   (OFS_TESTCASE_ID_BASE + 12) /* Testcase-ID 21512 */
#define OFS_TESTCASE_013   (OFS_TESTCASE_ID_BASE + 13) /* Testcase-ID 21513 */
#define OFS_TESTCASE_014   (OFS_TESTCASE_ID_BASE + 14) /* Testcase-ID 21514 */
#define OFS_TESTCASE_015   (OFS_TESTCASE_ID_BASE + 15) /* Testcase-ID 21515 */
#define OFS_TESTCASE_016   (OFS_TESTCASE_ID_BASE + 16) /* Testcase-ID 21516 */
#define OFS_TESTCASE_017   (OFS_TESTCASE_ID_BASE + 17) /* Testcase-ID 21517 */
#define OFS_TESTCASE_018   (OFS_TESTCASE_ID_BASE + 18) /* Testcase-ID 21518 */
#define OFS_TESTCASE_019   (OFS_TESTCASE_ID_BASE + 19) /* Testcase-ID 21519 */
#define OFS_TESTCASE_020   (OFS_TESTCASE_ID_BASE + 20) /* Testcase-ID 21520 */
#define OFS_TESTCASE_021   (OFS_TESTCASE_ID_BASE + 21) /* Testcase-ID 21521 */
#define OFS_TESTCASE_022   (OFS_TESTCASE_ID_BASE + 22) /* Testcase-ID 21522 */
#define OFS_TESTCASE_023   (OFS_TESTCASE_ID_BASE + 23) /* Testcase-ID 21523 */
#define OFS_TESTCASE_024   (OFS_TESTCASE_ID_BASE + 24) /* Testcase-ID 21524 */
#define OFS_TESTCASE_025   (OFS_TESTCASE_ID_BASE + 25) /* Testcase-ID 21525 */
#define OFS_TESTCASE_026   (OFS_TESTCASE_ID_BASE + 26) /* Testcase-ID 21526 */
#define OFS_TESTCASE_027   (OFS_TESTCASE_ID_BASE + 27) /* Testcase-ID 21527 */
#define OFS_TESTCASE_028   (OFS_TESTCASE_ID_BASE + 28) /* Testcase-ID 21528 */
#define OFS_TESTCASE_029   (OFS_TESTCASE_ID_BASE + 29) /* Testcase-ID 21529 */
#define OFS_TESTCASE_030   (OFS_TESTCASE_ID_BASE + 30) /* Testcase-ID 21530 */
#define OFS_TESTCASE_031   (OFS_TESTCASE_ID_BASE + 31) /* Testcase-ID 21531 */
#define OFS_TESTCASE_032   (OFS_TESTCASE_ID_BASE + 32) /* Testcase-ID 21531 */
#define OFS_TESTCASE_033   (OFS_TESTCASE_ID_BASE + 33) /* Testcase-ID 21533 */
#define OFS_TESTCASE_034   (OFS_TESTCASE_ID_BASE + 34) /* Testcase-ID 21534 */
#define OFS_TESTCASE_035   (OFS_TESTCASE_ID_BASE + 35) /* Testcase-ID 21535 */
#define OFS_TESTCASE_036   (OFS_TESTCASE_ID_BASE + 36) /* Testcase-ID 21536 */
#define OFS_TESTCASE_037   (OFS_TESTCASE_ID_BASE + 37) /* Testcase-ID 21537 */
#define OFS_TESTCASE_038   (OFS_TESTCASE_ID_BASE + 38) /* Testcase-ID 21538 */
#define OFS_TESTCASE_039   (OFS_TESTCASE_ID_BASE + 39) /* Testcase-ID 21539 */
#define OFS_TESTCASE_040   (OFS_TESTCASE_ID_BASE + 40) /* Testcase-ID 21540 */
#define OFS_TESTCASE_041   (OFS_TESTCASE_ID_BASE + 41) /* Testcase-ID 21541 */
#define OFS_TESTCASE_042   (OFS_TESTCASE_ID_BASE + 42) /* Testcase-ID 21542 */
#define OFS_TESTCASE_043   (OFS_TESTCASE_ID_BASE + 43) /* Testcase-ID 21543 */
#define OFS_TESTCASE_044   (OFS_TESTCASE_ID_BASE + 44) /* Testcase-ID 21544 */
#define OFS_TESTCASE_045   (OFS_TESTCASE_ID_BASE + 45) /* Testcase-ID 21545 */
#define OFS_TESTCASE_046   (OFS_TESTCASE_ID_BASE + 46) /* Testcase-ID 21546 */
#define OFS_TESTCASE_047   (OFS_TESTCASE_ID_BASE + 47) /* Testcase-ID 21547 */
#define OFS_TESTCASE_048   (OFS_TESTCASE_ID_BASE + 48) /* Testcase-ID 21548 */
#define OFS_TESTCASE_049   (OFS_TESTCASE_ID_BASE + 49) /* Testcase-ID 21549 */
#define OFS_TESTCASE_050   (OFS_TESTCASE_ID_BASE + 50) /* Testcase-ID 21550 */
#define OFS_TESTCASE_051   (OFS_TESTCASE_ID_BASE + 51) /* Testcase-ID 21551 */
#define OFS_TESTCASE_052   (OFS_TESTCASE_ID_BASE + 52) /* Testcase-ID 21552 */
#define OFS_TESTCASE_053   (OFS_TESTCASE_ID_BASE + 53) /* Testcase-ID 21553 */
#define OFS_TESTCASE_054   (OFS_TESTCASE_ID_BASE + 54) /* Testcase-ID 21554 */
#define OFS_TESTCASE_055   (OFS_TESTCASE_ID_BASE + 55) /* Testcase-ID 21555 */
#define OFS_TESTCASE_056   (OFS_TESTCASE_ID_BASE + 56) /* Testcase-ID 21556 */
#define OFS_TESTCASE_057   (OFS_TESTCASE_ID_BASE + 57) /* Testcase-ID 21557 */
#define OFS_TESTCASE_058   (OFS_TESTCASE_ID_BASE + 58) /* Testcase-ID 21558 */
#define OFS_TESTCASE_059   (OFS_TESTCASE_ID_BASE + 59) /* Testcase-ID 21559 */
#define OFS_TESTCASE_060   (OFS_TESTCASE_ID_BASE + 60) /* Testcase-ID 21560 */
#define OFS_TESTCASE_061   (OFS_TESTCASE_ID_BASE + 61) /* Testcase-ID 21561 */

/*HTTP SCHEME BEGIN*/
#define OFS_TESTCASE_062   (OFS_TESTCASE_ID_BASE + 62) /* Testcase-ID 21562 */
#define OFS_TESTCASE_063   (OFS_TESTCASE_ID_BASE + 63) /* Testcase-ID 21561 */
#define OFS_TESTCASE_064   (OFS_TESTCASE_ID_BASE + 64) /* Testcase-ID 21561 */
#define OFS_TESTCASE_065   (OFS_TESTCASE_ID_BASE + 65) /* Testcase-ID 21561 */
#define OFS_TESTCASE_066   (OFS_TESTCASE_ID_BASE + 66) /* Testcase-ID 21561 */
#define OFS_TESTCASE_067   (OFS_TESTCASE_ID_BASE + 67) /* Testcase-ID 21561 */
#define OFS_TESTCASE_068   (OFS_TESTCASE_ID_BASE + 68) /* Testcase-ID 21561 */
#define OFS_TESTCASE_069   (OFS_TESTCASE_ID_BASE + 69) /* Testcase-ID 21561 */
#define OFS_TESTCASE_070   (OFS_TESTCASE_ID_BASE + 70) /* Testcase-ID 21561 */
#define OFS_TESTCASE_071   (OFS_TESTCASE_ID_BASE + 71) /* Testcase-ID 21561 */
#define OFS_TESTCASE_072   (OFS_TESTCASE_ID_BASE + 72) /* Testcase-ID 21561 */
#define OFS_TESTCASE_073   (OFS_TESTCASE_ID_BASE + 73) /* Testcase-ID 21561 */
#define OFS_TESTCASE_074   (OFS_TESTCASE_ID_BASE + 74) /* Testcase-ID 21561 */
#define OFS_TESTCASE_075   (OFS_TESTCASE_ID_BASE + 75) /* Testcase-ID 21561 */
#define OFS_TESTCASE_076   (OFS_TESTCASE_ID_BASE + 76) /* Testcase-ID 21561 */
#define OFS_TESTCASE_077   (OFS_TESTCASE_ID_BASE + 77) /* Testcase-ID 21561 */
#define OFS_TESTCASE_078   (OFS_TESTCASE_ID_BASE + 78) /* Testcase-ID 21561 */
#define OFS_TESTCASE_079   (OFS_TESTCASE_ID_BASE + 79) /* Testcase-ID 21561 */
#define OFS_TESTCASE_080   (OFS_TESTCASE_ID_BASE + 80) /* Testcase-ID 21561 */
#define OFS_TESTCASE_081   (OFS_TESTCASE_ID_BASE + 81) /* Testcase-ID 21561 */
#define OFS_TESTCASE_082   (OFS_TESTCASE_ID_BASE + 82) /* Testcase-ID 21561 */
/*HTTP SCHEME END*/

/* Test case for Checking Object Creation with various modes */
STATUS OFS_001_ObjCreateForDiffSchemesAndModes(USHORT indx);

/* Test case for Checking Object Creation with ReadOnly mode */
STATUS OFS_005_ObjOpenInRDOnlyForDiffSchemes(USHORT indx);

/* Test case for Checking Object Read & Write with RDWR mode */
STATUS OFS_007_ObjReadWriteInRDWRForDiffSchemes(USHORT indx);

/* Test case for Checking the Object Read & Write in WRONLY mode */
STATUS OFS_009_ObjReadWriteInWRONLYForDiffSchemes(USHORT indx);

/* Test case for Checking the Object Read in RDONLY mode */
STATUS OFS_011_ObjReadInRDONLYForDiffSchemes(USHORT indx);

/* Test case for checking object write in read only mode*/
STATUS OFS_013_ObjWriteInRDOnlyForDiffSchemes(USHORT indx);

/* Test case for Checking Opening an object which is already open */
STATUS OFS_015_OpenObjWhichIsOpenForDiffSchemes(USHORT indx);

/* Test case for Checking Opening maximum objects for FFS */
STATUS OFS_017_OpenMaxFFSFiles(USHORT indx);

/* Test case for Checking Opening maximum objects for BFS*/
STATUS OFS_018_OpenMaxBFSFiles(USHORT indx);

/* Test case for Checking Opening an object with object name as NULL */
STATUS OFS_019_OpenObjectbyPassingNullParameter(USHORT indx);

/* Test case for Checking Reading Data Before Writing */
STATUS OFS_021_ReadObjBeforeWritingForFFS(USHORT indx);

/* Test case for Checking Reading Data Before Writing */
STATUS OFS_022_ReadObjBeforeWritingForBFS(USHORT indx);

/* Test case for writing  Data from offset less than object size */
STATUS OFS_023_WriteLengthFromOffsetWithInObjSizeForDiffSchemes(USHORT indx);

/* Test case for writing  Data from offset greater than object size for FFS*/
STATUS  OFS_025_WriteLengthFromOffsetExceedingObjSizeForFFS(USHORT indx);

/* Test case for writing  Data from offset greater than object size */
STATUS  OFS_026_WriteLengthFromOffsetExceedingObjSizeForBFS(USHORT indx);

/* Test case for writing  Data on a deleted or Non existing file */
STATUS OFS_027_WriteNonExistingFileForDiffSchemes(USHORT indx);

/* Test case for deleting on a already deleted or Non existing file for FFS */
STATUS OFS_029_DeleteNonExistingFileForFFS(USHORT indx);

/* Test case for deleting on a already deleted or Non existing file for BFS*/
STATUS OFS_030_DeleteNonExistingFileForBFS(USHORT indx);

/* Test case for reading data on a  deleted or Non existing file */
STATUS OFS_031_ReadNonExistingFileForDiffSchemes(USHORT indx);

/* Test case for deleting filename as NULL */
STATUS OFS_033_DeleteFileNameNull(USHORT indx);

/* Test case for opening a file with filename exceeding maximum characters */
STATUS OFS_034_FilenameExceedsMaximumCharactersForDiffSchemes(USHORT indx);

/*Test case for getting file information of a existing file*/
STATUS OFS_036_FileInfoExistingFileForDiffSchemes(USHORT indx);

/*Test case for getting file information of a Non existing file*/
STATUS OFS_038_FileInfoDeletedFileForDiffSchemes(USHORT indx);

/*Test case for creating a object of FileSize 256MB */
STATUS OFS_040_Create_FileSize256MBForDiffSchemes(USHORT indx);

/*Test case for opening a non existance object*/
STATUS OFS_042_OpenNonExistenceObj(USHORT indx);

/*Test case for writing on a file with offset calue greater than the object size for FFS*/
STATUS OFS_043_WriteWithOffsetValueGreaterThanObjectSizeForFSS(USHORT indx);

/*Test case for writing on a file with offset calue greater than the object size for BFS**/
STATUS OFS_044_WriteWithOffsetValueGreaterThanObjectSizeForBFS(USHORT indx);

/*Test case for deleting a object without before closing an object for FFS*/
STATUS OFS_045_DeleteObjBeforeCloseForFFS(USHORT indx);

/*Test case for deleting a object without before closing an object for BFS*/
STATUS OFS_046_DeleteObjBeforeCloseForBFS(USHORT indx);

/*Test case for creating an object in Invalid modes for FFS(R & R+)*/
STATUS OFS_047_CreateObjInvalidModesForFFS(USHORT indx);

/*Test case for creating an object in Invalid modes for BFS(R & R+)*/
STATUS OFS_049_CreateObjInvalidModesForBFS(USHORT indx);

/*Test case for creating an object without passing mode for FFS*/
STATUS OFS_051_CreateObjWithoutPassingModeForFFS(USHORT indx);

/*Test case for creating an object without passing mode for BFS*/
STATUS OFS_052_CreateObjWithoutPassingModeForBFS(USHORT indx);

/*Test case for creating an object without passing filename*/
STATUS OFS_053_CreateObjwithoutFilename(USHORT indx);

/*Test case for creating an object with existing filename for FFS*/
STATUS OFS_054_CreateObjwithExistingFilenameForFFS(USHORT indx);

/*Test case for creating an object with existing filename for FFS*/
STATUS OFS_055_CreateObjwithExistingFilenameForBFS(USHORT indx);

/*Test case for performing read operation after going and coming out of standby*/
STATUS OFS_056_ReadAfterStandbyForDiffSchemes(USHORT indx);

/*Test case for performing read write operation in standby mode*/
STATUS OFS_058_ReadWriteInStandbyForDiffSchemes(USHORT indx);

/*Test case for performing read operation after reopening a file*/
STATUS OFS_060_ReadAfterReopeningObjForDiffschemes(USHORT indx);

STATUS OFS_062_OpenStreamingDataForHTTPScheme(USHORT indx);
STATUS OFS_063_OpenPosterDataForHTTPScheme(USHORT indx);
STATUS OFS_064_OpenexStreamingDataForHTTPScheme(USHORT indx);
STATUS OFS_065_OpenexPosterDataForHTTPScheme(USHORT indx);
STATUS OFS_066_GetContentLengthForHTTPScheme(USHORT indx);
STATUS OFS_067_ReadDataPosterDataForHTTPScheme(USHORT indx);
STATUS OFS_068_ReadStreamingDataForHTTPScheme(USHORT indx);
STATUS OFS_069_AutoRedirectionPosterForHTTPScheme(USHORT indx);
STATUS OFS_070_AutoRedirectionStreamingForHTTPScheme(USHORT indx);
STATUS OFS_071_OFS_CachingForHTTPScheme(USHORT indx);
STATUS OFS_072_OFS_CachingNegativeForHTTPScheme(USHORT indx);
STATUS OFS_073_OFS_PersistanceConnStreamingForHTTPScheme(USHORT indx);
STATUS OFS_074_PersistanceConnPosterForHTTPScheme(USHORT indx);
STATUS OFS_075_DownLoadPriorityForHTTPScheme(USHORT indx);
STATUS OFS_076_NetworkErrorForHTTPScheme(USHORT indx);
STATUS OFS_077_HTTP404ErrorForHTTPScheme(USHORT indx);
STATUS OFS_078_HTTPErrorRespRequiredForHTTPScheme(USHORT indx);
STATUS OFS_079_HTTPChunkResponsePosterForHTTPScheme(USHORT indx);
STATUS OFS_080_HTTPChunkResponseStreamingForHTTPScheme(USHORT indx);
STATUS OFS_081_ObjectAcquisitionTimeOutForHTTPScheme(USHORT indx);
STATUS OFS_082_HTTPAuthenticationForHTTPScheme(USHORT indx);

#endif /* _OFS_TESTCASE_H_ */
