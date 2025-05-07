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
*  Project Name              : NDS Core Droid
*  Task/Module Name          : OFS
*  File Name                 : OFS_testcase.c
*  Author                    : Sandesh R
*  Originated                : 19/9/2011
*
*  Description               : OFS test cases
*
**************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "device.h"
#include "xtvtypes.h"

/* HDI includes */
/* none */


/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apiinit.h"
#include "apixdbg.h"
#include "api_ffs.h"
#include "api_cmm.h"
#include "apiofs.h"
#include "apisvm.h"

/* Intermodule includes */
#include "coredbg.h"
#include "bfs.h"

/* Intramodule includes */
#include "testsuite.h"
#include "ofs_testcase.h"


/* MACRO DECLERATIONS */
#define TEST_OFS_MAX_FILES_FFS           (20)                /*maximum number of objects*/
#define TEST_OFS_OBJECT_SIZE_1KB         (1024)              /*Object size 1KB*/
#define TEST_OFS_OBJECT_SIZE_1MB         (1024 * 1024)       /*Object size 1MB*/
#define TEST_OFS_OBJECT_SIZE_256MB       (256 * 1024 * 1024) /*Object size 256MB*/
#define TEST_OFS_INVALID_INDX            (1000)              /*Invalid object index*/


/* HTTP SCHEME BEGIN */
#define HTTP_CONTENT_LENGTH_STRING_LEN   (20)
ULONG f_ofs_obj_tag;
ULONG f_ofs_event;
STATUS f_ofs_status = NOT_OK;
/* HTTP SCHEME END */


/* ENUMS DECLERATIONS */
/* none */


/* STRUCTURE & UNION DECLERATIONS */
typedef struct test_ofs_tc_input_params
{
    ULONG   testcase_id;    /* TestCase_Id */
    UBYTE   *object_name;   /* Object Name */
    UBYTE   *mode;          /* Object Open Mode */
}TEST_OFS_TC_INPUT_PARAMS;


/* STATIC VARIABLE DECLERATIONS */
/* none */


/* GLOBAL VARIABLE DECLERATIONS */

TEST_OFS_TC_INPUT_PARAMS g_test_ofs_tc_input_params[] = {
/* index */ /*--testcase id--------file path-------------mode--*/
/*---------------------------------ObjOpen------------------------------------*/
/* 0 */     {OFS_TESTCASE_001, (UBYTE *)"ffs://testfile1.bin", (UBYTE *)"w+"},
/* 1 */     {OFS_TESTCASE_002, (UBYTE *)"ffs://testfile2.bin", (UBYTE *)"w"},
/* 2 */     {OFS_TESTCASE_003, (UBYTE *)"bfs://b://testfile3.bin", (UBYTE *)"w+"},
/* 3 */     {OFS_TESTCASE_004, (UBYTE *)"bfs://b://testfile4.bin", (UBYTE *)"w"},

/*---------------------------------ObjOpenInRD--------------------------------*/
/* 4 */     {OFS_TESTCASE_005, (UBYTE *)"ffs://testfile5.bin", (UBYTE *)"w+"},
/* 5 */     {OFS_TESTCASE_006, (UBYTE *)"bfs://b://testfile6.bin", (UBYTE *)"w+"},

/*-----------------------------ObjRead&WriteInRDWR----------------------------*/
/* 6 */     {OFS_TESTCASE_007, (UBYTE *)"ffs://testfile7.bin", (UBYTE *)"w+"},
/* 7 */     {OFS_TESTCASE_008, (UBYTE *)"bfs://b://testfile8.bin", (UBYTE *)"w+"},

/*-----------------------------ObjRead&WriteInWRONLY--------------------------*/
/* 8 */     {OFS_TESTCASE_009, (UBYTE *)"ffs://testfile9.bin", (UBYTE *)"w"},
/* 9 */     {OFS_TESTCASE_010, (UBYTE *)"bfs://b://testfile10.bin", (UBYTE *)"w"},

/*-------------------------------ObjReadInRDONLY------------------------------*/
/* 10 */    {OFS_TESTCASE_011, (UBYTE *)"ffs://testfile11.bin", (UBYTE *)"w+"},
/* 11 */    {OFS_TESTCASE_012, (UBYTE *)"bfs://b://testfile12.bin", (UBYTE *)"w+"},

/*-------------------------------ObjWriteInRDOnly-----------------------------*/
/* 12 */    {OFS_TESTCASE_013, (UBYTE *)"ffs://testfile13.bin", (UBYTE *)"w+"},
/* 13 */    {OFS_TESTCASE_014, (UBYTE *)"bfs://b://testfile14.bin", (UBYTE *)"w+"},

/*------------------------------OpenObjWhichIsOpen----------------------------*/
/* 14 */    {OFS_TESTCASE_015, (UBYTE *)"ffs://testfile15.bin", (UBYTE *)"w+"},
/* 15 */    {OFS_TESTCASE_016, (UBYTE *)"bfs://b://testfile16.bin", (UBYTE *)"w+"},

/*-----------------------------OpenMoreThan20Files----------------------------*/
/* 16 */    {OFS_TESTCASE_017, (UBYTE *)"ffs://testfile17.bin", (UBYTE *)"w+"},
/* 17 */    {OFS_TESTCASE_018, (UBYTE *)"bfs://b://testfile18.bin", (UBYTE *)"w+"},

/*---------------------------OpenObjectWithNullObjectName---------------------*/
/* 18 */    {OFS_TESTCASE_019, NULL, (UBYTE *)"w+"},

/*---------------------------OpenObjectWithModeAsNull-------------------------*/
/* 19 */    {OFS_TESTCASE_020, (UBYTE *)"ffs://testfile20.bin", NULL},

/*------------------------ReadDataBeforeWritingforFFS-------------------------*/
/* 20 */    {OFS_TESTCASE_021, (UBYTE *)"ffs://testfile21.bin", (UBYTE *)"w+"},

/*------------------------ReadDataBeforeWritingforBFS-------------------------*/
/* 21 */    {OFS_TESTCASE_022, (UBYTE *)"bfs://b://testfile22.bin", (UBYTE *)"w+"},

/*---------------------WriteLengthFromOffsetWithInObjSize---------------------*/
/* 22 */    {OFS_TESTCASE_023, (UBYTE *)"ffs://testfile23.bin", (UBYTE *)"w+"},
/* 23 */    {OFS_TESTCASE_024, (UBYTE *)"bfs://b://testfile24.bin", (UBYTE *)"w+"},

/*------------------WriteLengthFromOffsetExceedingObjSizeForFFS---------------*/
/* 24 */    {OFS_TESTCASE_025, (UBYTE *)"ffs://testfile25.bin", (UBYTE *)"w+"},

/*---------------WriteLengthFromOffsetExceedingObjSizeForBFS------------------*/
/* 25 */    {OFS_TESTCASE_026, (UBYTE *)"bfs://b://testfile26.bin", (UBYTE *)"w+"},

/*----------------------------WriteNonExistingFile----------------------------*/
/* 26 */    {OFS_TESTCASE_027, (UBYTE *)"ffs://testfile27.bin", (UBYTE *)"w+"},
/* 27 */    {OFS_TESTCASE_028, (UBYTE *)"bfs://b://testfile28.bin", (UBYTE *)"w+"},

/*---------------------------DeleteNonExistingFile----------------------------*/
/* 28 */    {OFS_TESTCASE_029, (UBYTE *)"ffs://testfile29.bin", (UBYTE *)"w+"},
/* 29 */    {OFS_TESTCASE_030, (UBYTE *)"bfs://b://testfile30.bin", (UBYTE *)"w+"},

/*-----------------------------ReadNonExistingFile----------------------------*/
/* 30 */    {OFS_TESTCASE_031, (UBYTE *)"ffs://testfile31.bin", (UBYTE *)"w+"},
/* 31 */    {OFS_TESTCASE_032, (UBYTE *)"bfs://b://testfile32.bin", (UBYTE *)"w+"},

/*---------------------------DeleteObjectWithNameAsNull-----------------------*/
/* 32 */    {OFS_TESTCASE_033, NULL, (UBYTE *)"w"},

/*----------------OpenObjectWithFileNameExceedingMaxCharacters----------------*/
/* 33 */    {OFS_TESTCASE_034, (UBYTE *)"ffs://testfile34aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaabbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbccccccccccccccccccccccccccccccccccccccccccccccccccccddddddddddddddddddddddddddddddddddddddddddddddddddeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeffffffffff.bin", (UBYTE *)"w+"},
/* 34 */    {OFS_TESTCASE_035, (UBYTE *)"bfs://b://testfile35aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaabbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbccccccccccccccccccccccccccccccccccccccccccccccccccccddddddddddddddddddddddddddddddddddddddddddddddddddeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeffffffffff.bin", (UBYTE *)"w+"},

/*-----------------------GetObjectInformationOfExistingFile-------------------*/
/* 35 */    {OFS_TESTCASE_036, (UBYTE *)"ffs://testfile36.bin", (UBYTE *)"w+"},
/* 36 */    {OFS_TESTCASE_037, (UBYTE *)"bfs://b://testfile37.bin", (UBYTE *)"w+"},

/*----------------------GetObjectInformationOfDeletedFile---------------------*/
/* 37 */    {OFS_TESTCASE_038, (UBYTE *)"ffs://testfile38.bin", (UBYTE *)"w+"},
/* 38 */    {OFS_TESTCASE_039, (UBYTE *)"bfs://b://testfile39.bin", (UBYTE *)"w+"},

/*-----------------------------Create_FileSize256MB---------------------------*/
/* 39 */    {OFS_TESTCASE_040, (UBYTE *)"ffs://testfile40.bin", (UBYTE *)"w+"},
/* 40 */    {OFS_TESTCASE_041, (UBYTE *)"bfs://b://testfile41.bin", (UBYTE *)"w+"},

/*----------------------------OpenNonExistenceObj-----------------------------*/
/* 41 */    {OFS_TESTCASE_042, NULL , (UBYTE *)"w+"},

/*---------------WriteWithOffsetValueGreaterThanObjectSizeForFSS--------------*/
/* 42 */    {OFS_TESTCASE_043, (UBYTE *)"ffs://testfile43.bin", (UBYTE *)"w+"},

/*--------------WriteWithOffsetValueGreaterThanObjectSizeForBSS---------------*/
/* 43 */    {OFS_TESTCASE_044, (UBYTE *)"bfs://b://testfile44.bin", (UBYTE *)"w+"},

/*----------------------------DeleteObjBeforeClose----------------------------*/
/* 44 */    {OFS_TESTCASE_045, (UBYTE *)"ffs://testfile45.bin", (UBYTE *)"w+"},
/* 45 */    {OFS_TESTCASE_046, (UBYTE *)"bfs://b://testfile46.bin", (UBYTE *)"w+"},

/*-------------------------CreateObjInvalidModeForFFS-------------------------*/
/* 46 */    {OFS_TESTCASE_047, (UBYTE *)"ffs://testfile47.bin", (UBYTE *)"R"},
/* 47 */    {OFS_TESTCASE_048, (UBYTE *)"ffs://testfile48.bin", (UBYTE *)"R+"},

/*-------------------------CreateObjInvalidModeForBFS-------------------------*/
/* 49 */    {OFS_TESTCASE_049, (UBYTE *)"bfs://b://testfile49.bin", (UBYTE *)"R"},
/* 50 */    {OFS_TESTCASE_050, (UBYTE *)"bfs://b://testfile50.bin", (UBYTE *)"R+"},

/*-----------------------CreateObjWithoutModeForDiffSchemes-------------------*/
/* 48 */    {OFS_TESTCASE_051, (UBYTE *)"ffs://testfile51.bin", (UBYTE *)" "},
/* 51 */    {OFS_TESTCASE_052, (UBYTE *)"bfs://b://testfile52.bin", (UBYTE *)" "},

/*------------------------CreateObjwithoutPassingFilename---------------------*/
/* 52 */    {OFS_TESTCASE_053, (UBYTE *)" ", (UBYTE *)"w+"},

/*------------------------CreateObjwithExistingFilename-----------------------*/
/* 53 */    {OFS_TESTCASE_054, (UBYTE *)"ffs://testfile54.bin", (UBYTE *)"w+"},
/* 54 */    {OFS_TESTCASE_055, (UBYTE *)"bfs://b://testfile55.bin", (UBYTE *)"w+"},

/*------------------------------ReadAfterStandby------------------------------*/
/* 55 */    {OFS_TESTCASE_056, (UBYTE *)"ffs://testfile56.bin", (UBYTE *)"w+"},
/* 56 */    {OFS_TESTCASE_057, (UBYTE *)"bfs://b://testfile57.bin", (UBYTE *)"w+"},

/*-----------------------------ReadWriteInStandby-----------------------------*/
/* 57 */    {OFS_TESTCASE_058, (UBYTE *)"ffs://testfile58.bin", (UBYTE *)"w+"},
/* 58 */    {OFS_TESTCASE_059, (UBYTE *)"bfs://b://testfile59.bin", (UBYTE *)"w+"},

/*-----------------------------ReadWriteInStandby-----------------------------*/
/* 59 */    {OFS_TESTCASE_060, (UBYTE *)"ffs://testfile60.bin", (UBYTE *)"w+"},
/* 60 */    {OFS_TESTCASE_061, (UBYTE *)"bfs://b://testfile61.bin", (UBYTE *)"w+"},

/* HTTP SHEME BEGIN */
/* 61 */    {OFS_TESTCASE_062, (UBYTE *)"http://10.100.88.171/Droid/a.gif", (UBYTE *)"r"},
/* 62 */    {OFS_TESTCASE_063, (UBYTE *)"http://10.100.88.171/Droid/b.gif", (UBYTE *)"r"},
/* 63 */    {OFS_TESTCASE_064, (UBYTE *)"http://10.100.88.171/Droid/c.gif", (UBYTE *)"r"},
/* 64 */    {OFS_TESTCASE_065, (UBYTE *)"http://10.100.88.171/Droid/d.gif", (UBYTE *)"r"},
/* 65 */    {OFS_TESTCASE_066, (UBYTE *)"http://10.100.88.171/Droid/e.gif", (UBYTE *)"r"},
/* 66 */    {OFS_TESTCASE_067, (UBYTE *)"http://10.100.88.171/Droid/f.gif", (UBYTE *)"r"},
/* 67 */    {OFS_TESTCASE_068, (UBYTE *)"http://10.100.88.171/Droid/g.gif", (UBYTE *)"r"},
/* 68 */    {OFS_TESTCASE_069, (UBYTE *)"http://10.100.88.171/Droid/h.gif", (UBYTE *)"r"},
/* 69 */    {OFS_TESTCASE_070, (UBYTE *)"http://10.100.88.171/Droid/i.gif", (UBYTE *)"r"},
/* 70 */    {OFS_TESTCASE_071, (UBYTE *)"http://10.100.88.171/Droid/j.gif", (UBYTE *)"r"},
/* 71 */    {OFS_TESTCASE_072, (UBYTE *)"http://10.100.88.171/Droid/k.gif", (UBYTE *)"r"},
/* 72 */    {OFS_TESTCASE_073, (UBYTE *)"http://10.100.88.171/Droid/l.gif", (UBYTE *)"r"},
/* 73 */    {OFS_TESTCASE_074, (UBYTE *)"http://10.100.88.171/Droid/m.gif", (UBYTE *)"r"},
/* 74 */    {OFS_TESTCASE_075, (UBYTE *)"http://10.100.88.171/Droid/n.gif", (UBYTE *)"r"},
/* 75 */    {OFS_TESTCASE_076, (UBYTE *)"http://10.100.88.171/NDS_Teamouting/20120608_113637.jpg", (UBYTE *)"r"},
/* 76 */    {OFS_TESTCASE_077, (UBYTE *)"http://10.100.88.171/NDS_Teamouting/abc", (UBYTE *)"r"},
/* 77 */    {OFS_TESTCASE_078, (UBYTE *)"http://10.100.88.171/Droid/o.gif", (UBYTE *)"r"},
/* 78 */    {OFS_TESTCASE_079, (UBYTE *)"http://10.100.88.171/Droid/p.gif", (UBYTE *)"r"},
/* 79 */    {OFS_TESTCASE_080, (UBYTE *)"http://10.100.88.171/Droid/q.gif", (UBYTE *)"r"},
/* 80 */    {OFS_TESTCASE_081, (UBYTE *)"http://10.100.88.171/Droid/r.gif", (UBYTE *)"r"},
/* 81 */    {OFS_TESTCASE_082, (UBYTE *)"http://10.100.88.171/Droid/s.gif", (UBYTE *)"r"},
/* HTTP SHEME END */
                            };

/* STATIC FUNCTION DECLERATIONS */


/* Prototype function for Test_OFS_CheckForFileExistence() */
static STATUS Test_OFS_CheckForFileExistence(const char * testcase_displayname,
                                  USHORT indx,
                                  ULONG obj_size,
                                  OBJ_TAG *obj_tag);
                                  
/* Prototype function for Test_OFS_ObjectOpen() */
static STATUS Test_OFS_ObjectOpen(const char * testcase_displayname,
                USHORT indx, ULONG obj_size, OBJ_TAG *obj_tag,
                STATUS expected_err_status);

/* Prototype function for Test_OFS_ObjectClose() */
static STATUS Test_OFS_ObjectClose(const char * testcase_displayname,
                USHORT indx, OBJ_TAG obj_tag, STATUS expected_err_status);

/* Prototype function for Test_OFS_ObjectRemove() */
static STATUS Test_OFS_ObjectRemove(const char * testcase_displayname,
                USHORT indx, OBJ_TAG obj_tag, STATUS expected_err_status);

/* Prototype function for Test_OFS_ObjectWrite() */
static STATUS Test_OFS_ObjectWrite(const char * testcase_displayname,
                USHORT indx, ULONG bytes_to_write, OBJ_TAG obj_tag,
                UBYTE *write_buffer, STATUS expected_err_status);

/* Prototype function for Test_OFS_ObjectRead() */
static STATUS Test_OFS_ObjectRead(const char * testcase_displayname,
                USHORT indx, ULONG bytes_to_read, OBJ_TAG obj_tag,
                UBYTE *read_buffer, STATUS expected_err_status);

/* Prototype function for Test_OFS_Entry() */
static void Test_OFS_Entry(const char * testcase_displayname, USHORT indx);

/* Prototype function for Test_OFS_Exit() */
static void Test_OFS_Exit(const char * testcase_displayname, USHORT indx,
                STATUS status, STATUS expected_err_status);

/* Prototype function for Test_OFS_ObjectOffsetSeek() */
static STATUS Test_OFS_ObjectOffsetSeek(const char * testcase_displayname,
                ULONG offset_value, OBJ_TAG obj_tag, STATUS expected_err_status);

/* Prototype function for Test_OFS_ObjectReadWriteCompare() */
static STATUS Test_OFS_ObjectReadWriteCompare(const char * testcase_displayname,
                ULONG bytes_to_read, UBYTE *write_buffer, UBYTE *read_buffer,
                STATUS expected_err_status);

/* HTTP SHEME BEGIN */

#define TEST_OFS_SEM_OS_TIME_OUT_25_SEC         (100 * 60)  /* 25 sec, OSSemPend() will take timeout value in ticks(100 ticks = 1 sec) */

void Test_OFS_Callback(ULONG event, void *payload, UBYTE payload_size);

static void Test_OFS_SetUpdatedStatus(OBJ_TAG *obj_tag, STATUS status, ULONG event);

static void Test_OFS_GetUpdatedStatus(OBJ_TAG *obj_tag, const char * testcase_displayname, STATUS *status, ULONG *event);

static STATUS Test_OFS_APIOfsCreateObjectTag(const char * testcase_displayname,
                                  USHORT indx,
                                  OBJ_TAG *obj_tag, OFSFNCLBK Test_OFS_Callback,
                                  STATUS expected_err_status);

static STATUS Test_OFS_APIOfsSetObjectProperty(const char * testcase_displayname,
                                  USHORT indx,
                                  OBJ_TAG *obj_tag, OFS_OBJ_PROPERTY *obj_property,
                                  STATUS expected_err_status);

static STATUS Test_OFS_APIOfsGetObjectProperty(const char * testcase_displayname,
                                  USHORT indx,
                                  OBJ_TAG *obj_tag, OFS_OBJ_PROPERTY *obj_property,
                                  STATUS expected_err_status);

static STATUS Test_OFS_ObjectOpenEx(const char * testcase_displayname,
                                  USHORT indx,
                                  ULONG obj_size,
                                  OBJ_TAG *obj_tag, OFSFNCLBK Test_OFS_Callback,
                                  STATUS expected_err_status);

static STATUS Test_OFS_ReadObjectHTTPScheme(const char * testcase_displayname,
                                  USHORT indx,
                                  ULONG obj_size,
                                  OBJ_TAG *obj_tag,
                                  STATUS expected_err_status);

static STATUS Test_OFS_ObjectCloseEx(const char * testcase_displayname,
                                   USHORT indx,
                                   OBJ_TAG obj_tag, OFSFNCLBK Test_OFS_Callback,
                                   STATUS expected_err_status);

/* HTTP SHEME END */

/* STATIC FUNCTION IMPLEMENTATIONS */



/******************************************************************************
*
*  Function Name   : Test_OFS_CheckForFileExistence
*
*  Description     : Wrapper function to perform OFS object file existence.
*
*  Parameters      : [IN] string testcase_displayname ==> Testcase name for
*                         display
*                    [IN] indx  ==> Index to object name and modes.
*                    [IN] obj_size  ==> ofs object size.
*                    [OUT] *obj_tag ==> pointer to reference of the obj_tag
*                          after the object is opened.
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/

static STATUS Test_OFS_CheckForFileExistence(const char * testcase_displayname,
                                  USHORT indx,
                                  ULONG obj_size,
                                  OBJ_TAG *obj_tag)
{
    STATUS ret_status = OK;
    STATUS ofs_status = OK;

    /*Opening an object in read*/
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "%s, APIOfsObjectOpen called in read mode, obj_name =[%s], [mode] = [%s], [obj_tag] = [%u]",
                    testcase_displayname,
                    g_test_ofs_tc_input_params[indx].object_name,
                    (UBYTE *)"r", *obj_tag));

    ofs_status = APIOfsObjectOpen(
                        g_test_ofs_tc_input_params[indx].object_name,
                        (UBYTE *)"r", obj_size, obj_tag);

    if(ofs_status == OK)
    {
        
        DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, " ",
        " %s, <<<<< APIOfsObjectOpen - succesful. File exists. close and remove this file >>>>> , [ofs_status] = [%u] ,[obj_tag]= [%u]",
          testcase_displayname, ofs_status, *obj_tag));

         /* Remove object */
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " ",
                "%s, APIOfsObjectRemove called as file is already existing, [Object_name]:[%s]",
                testcase_displayname,
                g_test_ofs_tc_input_params[indx].object_name));

            ofs_status = APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);

             if(ofs_status != OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, " ",
                            "%s, <<<<< APIOfsObjectRemove - FAILED. Error >>>>>[ofs_status][obj_tag]:[%u][%u]",
                            testcase_displayname, ofs_status,
                            obj_tag));

                ret_status = NOT_OK;
            }                           
      
    }else{
    DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, " ",
        " %s, <<<<< APIOfsObjectOpen. File doesnot exist. >>>>> , [ofs_status] = [%u] ,[obj_tag]= [%u]",
          testcase_displayname, ofs_status, *obj_tag));
    }

    return (ret_status);
}



/******************************************************************************
*
*  Function Name   : Test_OFS_ObjectOpen
*
*  Description     : Wrapper function to perform OFS object open.
*                    [steps]:
*                    1)Open object using APIOfsObjectOpen()
*                    2)Compare ofs_status and expected_error_status.
*
*  Parameters      : [IN] string testcase_displayname ==> Testcase name for
*                         display
*                    [IN] indx  ==> Index to object name and modes.
*                    [IN] obj_size  ==> ofs object size.
*                    [OUT] *obj_tag ==> pointer to reference of the obj_tag
*                          after the object is opened.
*                    [IN] expected_err_status ==> expected error status for
*                          comparision with the actual ofs_status.
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/

static STATUS Test_OFS_ObjectOpen(const char * testcase_displayname,
                                  USHORT indx,
                                  ULONG obj_size,
                                  OBJ_TAG *obj_tag,
                                  STATUS expected_err_status)
{
    STATUS ofs_status = OK;

    /*Opening an object */
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "%s, APIOfsObjectOpen called, obj_name =[%s], [mode] = [%s], [obj_tag] = [%u]",
                    testcase_displayname,
                    g_test_ofs_tc_input_params[indx].object_name,
                    g_test_ofs_tc_input_params[indx].mode, *obj_tag));

    ofs_status = APIOfsObjectOpen(
                        g_test_ofs_tc_input_params[indx].object_name,
                        g_test_ofs_tc_input_params[indx].mode, obj_size, obj_tag);

    if(ofs_status != expected_err_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, " ",
        " %s, <<<<< APIOfsObjectOpen - FAILED >>>>> expected_error_status = [%u], [ofs_status] = [%u] ,[obj_tag]= [%u]",
          testcase_displayname, expected_err_status, ofs_status, *obj_tag));

        ofs_status = NOT_OK;
    }

    return (ofs_status);
}

/******************************************************************************
*
*  Function Name   : Test_OFS_ObjectClose
*
*  Description     : Wrapper function to perform OFS object close.
*                    [steps]:
*                    1)close the object using APIOfsObjectClose()
*                    2)Compare ofs_status and expected_error_status.
*
*  Parameters      : [IN] string testcase_displayname ==> Testcase name for display
*                    [IN] indx  ==> Index to object name and modes.
*                    [IN] obj_tag ==> obj_tag for reference to the object
*                    [IN] expected_err_status ==> expected error status for
*                         comparision with the actual ofs_status.
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/

static STATUS Test_OFS_ObjectClose(const char * testcase_displayname,
                                   USHORT indx,
                                   OBJ_TAG obj_tag,
                                   STATUS expected_err_status)
{
    STATUS ofs_status = OK;

    /* close object */
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " ",
                    "%s, APIOfsObjectClose called, [obj_tag]:[%u]",
                    testcase_displayname,  obj_tag));

    ofs_status = APIOfsObjectClose(obj_tag);

    if(ofs_status != expected_err_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, " ",
                    "%s, <<<<< APIOfsObjectClose - FAILED >>>>> [expected_err_status][ofs_status][obj_tag]:[%u][%u][%u]",
                    testcase_displayname, expected_err_status, ofs_status,
                    obj_tag));

        ofs_status = NOT_OK;
    }
    return ofs_status;
}


/******************************************************************************
*
*  Function Name   : Test_OFS_ObjectRemove
*
*  Description     : Wrapper function to perform OFS object Remove.
*                    [steps]:
*                    1)Remove object using APIOfsObjectRemove()
*                    2)Compare ofs_status and expected_error_status.
*
*  Parameters      : [IN] string testcase_displayname ==> Testcase name for
*                         display
*                    [IN] indx  ==> Index to object name and modes.
*                    [IN] obj_tag ==> obj_tag for reference to the object
*                    [IN] expected_err_status ==> expected error status for
*                         comparision with the actual ofs_status.
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/

static STATUS Test_OFS_ObjectRemove(const char * testcase_displayname,
                                    USHORT indx,
                                    OBJ_TAG obj_tag,
                                    STATUS expected_err_status)
{
    STATUS ofs_status = OK;

    /* Remove object */
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " ",
                    "%s, APIOfsObjectRemove called, [Object_name][obj_tag]:[%s][%u]",
                    testcase_displayname,
                    g_test_ofs_tc_input_params[indx].object_name, obj_tag));

    ofs_status = APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);

    if(ofs_status != expected_err_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, " ",
                    "%s, <<<<< APIOfsObjectRemove - FAILED >>>>> [expected_err_status][ofs_status][obj_tag]:[%u][%u][%u]",
                    testcase_displayname, expected_err_status, ofs_status,
                    obj_tag));

        ofs_status = NOT_OK;
    }
    return ofs_status;
}

/******************************************************************************
*
*  Function Name   : Test_OFS_ObjectWrite
*
*  Description     : Wrapper function to perform OFS object write.
*                    [steps]:
*                    1)Assign the data into write buffer
*                    2)Write object using APIOfsObjectWriteData()
*                    3)Compare ofs_status and expected_error_status.
*                    4)If expected_error_status and ofs_status are OK,
*                      compare bytes_to_write and bytes_written_to_obj.
*
*  Parameters      : [IN] string testcase_displayname ==> Testcase name for
*                         display
*                    [IN] indx  ==> Index to object name and modes.
*                    [IN] bytes_to_write ==> Number of bytes to be written on
*                         the object.
*                    [IN] obj_tag ==> obj_tag for reference to the object
*                    [IN] *write_buffer ==> pointer to starting address of the
*                          write_buffer
*                    [IN] expected_err_status ==> expected error status for
*                         comparision with the actual ofs_status.
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/

static STATUS Test_OFS_ObjectWrite(const char * testcase_displayname,
                                   USHORT indx,
                                   ULONG bytes_to_write,
                                   OBJ_TAG obj_tag,
                                   UBYTE *write_buffer,
                                   STATUS expected_err_status)
{
    STATUS ofs_status           = OK;
    ULONG  bytes_written_to_obj = 0;
    ULONG  write_data           = 0;
    ULONG  count                = 0;

    /* Assigning data into the write_buffer */
    for(count = 0; count < bytes_to_write; count++)
    {
        write_buffer[count] = write_data++;
    }

    /* Write object */
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " ",
                    "%s, APIOfsObjectWrite called ,  [obj_tag]:[%u]",
                    testcase_displayname, obj_tag));

     ofs_status = APIOfsObjectWriteData(obj_tag,(const UBYTE *) write_buffer,
                    bytes_to_write, TRUE, &bytes_written_to_obj);

    if(ofs_status != expected_err_status )
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, " ",
                    "%s, <<<<< APIOfsObjectWrite - FAILED >>>>>,  [expected_err_status][ofs_status][obj_tag][bytes_written_to_obj][bytes_to_write]:[%u][%u][%u][%u][%u]",
                    testcase_displayname,expected_err_status,ofs_status,
                    obj_tag, bytes_written_to_obj, bytes_to_write));

        ofs_status = NOT_OK;
    }

    if ((expected_err_status == OK) && (ofs_status == OK))
    {
        /*Comparision between bytes to write and bytes written to file */
        if(bytes_to_write != bytes_written_to_obj)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, " ",
                    "%s,bytes length mismatch <<<<< APIOfsObjectRead - FAILED >>>>>, [expected_err_status]= [%u], [ofs_status] = [%u], [obj_tag] = [%u], [bytes_written_from_obj] = %u, [bytes_to_write] = %u",
                    testcase_displayname, expected_err_status,ofs_status,
                    obj_tag, bytes_written_to_obj, bytes_to_write));

            ofs_status = NOT_OK;
        }

    }
    return ofs_status;

}

/******************************************************************************
*
*  Function Name   : Test_OFS_ObjectRead
*
*  Description     : Wrapper function to perform OFS object Read.
*                    [steps]:
*                    1)Read the object using APIOfsObjectReadData()
*                    2)Compare ofs_status and expected_error_status.
*                    3)If expected_error_status and ofs_status are OK, compare
*                      bytes_to_read and bytes_read_from_obj.
*
*  Parameters      : [IN] string testcase_displayname ==> Testcase name for
*                         display
*                    [IN] indx  ==> Index to object name and modes.
*                    [IN] bytes_to_read ==> Number of bytes to be read from
*                         the object.
*                    [IN] obj_tag ==> obj_tag for reference to the object.
*                    [IN] *read_buffer  ==> pointer to starting address of the
*                          read_buffer
*                    [IN] expected_err_status ==> expected error status for
*                         comparision with the actual ofs_status.
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/

static STATUS Test_OFS_ObjectRead(const char * testcase_displayname,
                                  USHORT indx,
                                  ULONG bytes_to_read,
                                  OBJ_TAG obj_tag,
                                  UBYTE *read_buffer,
                                  STATUS expected_err_status)
{

    STATUS ofs_status = OK;
    ULONG  bytes_read_from_obj = 0;

    /* Read object */
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " ",
                    "%s, APIOfsObjectRead called, [obj_tag]:[%u]",
                    testcase_displayname, obj_tag));

    ofs_status = APIOfsObjectReadData(obj_tag, read_buffer,
                    bytes_to_read, TRUE, &bytes_read_from_obj);

    if(ofs_status != expected_err_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, " ",
                    "%s, <<<<< APIOfsObjectRead - FAILED >>>>>, [expected_err_status]= [%u], [ofs_status] = [%u], [obj_tag] = [%u], [bytes_read_from_obj] = %u, [bytes_to_read] = %u",
                    testcase_displayname, expected_err_status, ofs_status,
                    obj_tag, bytes_read_from_obj, bytes_to_read));

        ofs_status = NOT_OK;
    }

    if ((expected_err_status == OK) && (ofs_status == OK))
    {
        /* Comparision between bytes to read and bytes read from file */
        if(bytes_to_read != bytes_read_from_obj)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, " ",
                    "%s,bytes length mismatch <<<<< APIOfsObjectRead - FAILED >>>>>, [expected_err_status]= [%u], [ofs_status] = [%u], [obj_tag] = [%u], [bytes_read_from_obj] = %u, [bytes_to_read] = %u",
                    testcase_displayname, expected_err_status,ofs_status,
                    obj_tag, bytes_read_from_obj, bytes_to_read));

            ofs_status = NOT_OK;
        }
    }
    return ofs_status;
}


/******************************************************************************
*
*  Function Name   : Test_OFS_Entry
*
*  Description     : Wrapper function to print OFS entry debug messages.
*                    [steps]:
*                    1)Print OFS entry debug messages
*
*  Parameters      :[IN] string testcase_displayname ==> Testcase name for
*                         display
*                   [IN] indx   ==> Index to object name and modes.
*
*  Returns         : none
*
******************************************************************************/
static void Test_OFS_Entry(const char * testcase_displayname,
                           USHORT indx)
{
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "%s, [indx][testcase_id]:[%u][%u] -- ENTRY --",
                    testcase_displayname, indx,
                    g_test_ofs_tc_input_params[indx].testcase_id));

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,  " ",
                    "%s, [object_name][mode]:[%s][%s]", testcase_displayname,
                    g_test_ofs_tc_input_params[indx].object_name,
                    g_test_ofs_tc_input_params[indx].mode));

}
/******************************************************************************
*
*  Function Name   : Test_OFS_Exit
*
*  Description     : Wrapper function to print OFS exit debug messages.
*                    [steps]:
*                    1)if actual status and expected error status are OK,
*                      print PASSED debug message else FAILED debug message.
*                    2)Print Exit debug message.
*
*  Parameters      : [IN] string testcase_displayname ==> Testcase name for
*                         display
*                    [IN] indx  ==> Index to object name and modes.
*                    [IN] status ==> Actual status of the testcase
*                    [IN] expected_err_status ==> expected error status for
*                         comparision with the actual ofs_status.
*
*  Returns         : none
*
******************************************************************************/
static void Test_OFS_Exit(const char * testcase_displayname,
                          USHORT indx,
                          STATUS status,
                          STATUS expected_err_status)
{
    if(status == expected_err_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE," ",
                    "%s, <<< [indx][TC_id]:[%u][%u]- PASSED >>>",
                    testcase_displayname, indx,
                    g_test_ofs_tc_input_params[indx].testcase_id));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,  " ",
                    "%s, <<< [indx][TC_id]:[%u][%u]- FAILED >>>",
                    testcase_displayname, indx,
                    g_test_ofs_tc_input_params[indx].testcase_id));

    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " ",
                    "%s, [indx][testcase_id]:[%u][%u],  status = [%u]-EXIT-",
                    testcase_displayname, indx,
                    g_test_ofs_tc_input_params[indx].testcase_id, status));
}

/******************************************************************************
*
*  Function Name   : Test_OFS_ObjectOffsetSeek
*
*  Description     : Wrapper function to set the offset position based on the
*                    offset value
*                    [steps]:
*                    1)set the offset value to poffset.data[0].
*                    2)seek the offset using APIOfsObjectSeek()
*
*  Parameters      : [IN] string testcase_displayname ==> Testcase name for
*                         display
*                    [IN] offset    ==> offset value for seek.
*                    [IN] obj_tag ==> obj_tag for getting  the reference of the
*                         object.
*                    [IN] expected_err_status ==> expected error status for
*                         comparision with the actual ofs_status.
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/
STATUS Test_OFS_ObjectOffsetSeek(const char * testcase_displayname,
                                 ULONG offset_value,
                                 OBJ_TAG obj_tag,
                                 STATUS expected_err_status)
{
    STATUS          ofs_status = OK;
    MW_LONG64       poffset;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " ",
                    "%s, APIOfsObjectSeek called,[obj_tag]:[%u],[offset value]:[%u]",
                    testcase_displayname, obj_tag, offset_value));

    poffset.data[0] = offset_value;

    /* Offset object seek*/
    ofs_status = APIOfsObjectSeek (obj_tag, OFS_SEEK_SET, &poffset);

    if(ofs_status != expected_err_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, " ",
                    "%s, <<<<< APIOfsObjectSeek - FAILED >>>>>, [expected_err_status][ofs_status][obj_tag]:[%u][%u][%u]",
                    testcase_displayname, expected_err_status, ofs_status,
                    obj_tag));

        ofs_status = NOT_OK;
    }
    return ofs_status;

}

/******************************************************************************
*
*  Function Name   : Test_OFS_ObjectReadWriteCompare
*
*  Description     : Wrapper function to compare read and write buffers.
*                    [steps]:
*                    1)Use memcmp function to compare to read buffer and write
*                      buffer
*
*  Parameters      : [IN] string testcase_displayname ==> Testcase name for
*                         display
*                    [IN] bytes_to_read ==> Number of bytes to be compared
*                    [IN] *write_buffer ==> pointer to starting address of the
*                          write_buffer
*                    [IN] *read_buffer  ==> pointer to starting address of the
*                          read_buffer
*                    [IN] expected_err_status ==> expected error status for
*                         comparision with the actual ofs_status.
*
*  Parameters      : [IN] string testcase_displayname ==> Testcase name for display
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/
STATUS Test_OFS_ObjectReadWriteCompare(const char * testcase_displayname,
                                       ULONG bytes_to_read,
                                       UBYTE * write_buffer,
                                       UBYTE * read_buffer,
                                       STATUS expected_err_status)
{

    STATUS ofs_status = OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " ",
                    "%s, <<<<<<<Test_OFS_ObjectReadWriteCompare>>>>>>>>>",
                    testcase_displayname));

    /* Comparision between read & write data */
    if(memcmp(write_buffer, read_buffer, bytes_to_read) == 0)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, " ",
                    "%s, Read buffer & write buffer matched",
                    testcase_displayname));

    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "\n",
                    "%s, <<<<< FAILED: Read buffer & write buffer values doesn't match >>>>>, [expected_err_status][ofs_status]:[%u][%u]",
                    testcase_displayname, expected_err_status, ofs_status ));

            ofs_status = NOT_OK;
    }
    return ofs_status;
}



/* HTTP SCHEME BEGIN */


void Test_OFS_Callback(ULONG event, void *payload, UBYTE payload_size)
{
    STATUS status = OK, post = NOT_OK;
    PL_OFS_OBJ_RESPONSE_RECEIVED *pl_ofs_obj_response_received = (PL_OFS_OBJ_RESPONSE_RECEIVED *) payload;
    ULONG obj_tag = pl_ofs_obj_response_received->object_tag;
    PL_OFS_CHUNK_ACQUIRED *pl_chunk_acquired;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
          "Test_OFS_Callback , [obj_tag] = [%u], [status] = [%d] [payload_size] = [%d]",
                     obj_tag, status, payload_size));
    switch(event)
    {

        case EV_OFS_REQUEST_ACK_NO_REPLY:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "Test_OFS_Callback  EV_OFS_REQUEST_ACK_NO_REPLY, [obj_tag] = [%u]", obj_tag));
            break;
        }

        case EV_OFS_OBJECT_ACQUIRED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "Test_OFS_Callback  EV_OFS_OBJECT_ACQUIRED, [obj_tag] = [%u]", obj_tag));
            post = OK;
            break;
        }

        case EV_OFS_OBJECT_NOT_ACQUIRED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "Test_OFS_Callback  EV_OFS_OBJECT_NOT_ACQUIRED, [obj_tag] = [%u]", obj_tag));
            post = OK;
            break;
        }
        case EV_OFS_OBJECT_CLOSE_SUCCESS:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "OFS_Callback  EV_OFS_OBJECT_CLOSE_SUCCESS, [obj_tag] = [%u]", obj_tag));
            post = OK;
            break;
        }

        case EV_OFS_OBJ_HEADER_ACQUIRED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "Test_OFS_Callback  EV_OFS_OBJ_HEADER_ACQUIRED, [obj_tag] = [%u]", obj_tag));
            break;
        }

        case EV_OFS_OBJ_RESPONSE_RECEIVED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "Test_OFS_Callback  EV_OFS_OBJ_RESPONSE_RECEIVED, [obj_tag] = [%u]", obj_tag));
            post = OK;
            break;
        }

        case EV_OFS_CHUNK_ACQUIRED:
        {
            pl_chunk_acquired = (PL_OFS_CHUNK_ACQUIRED *) payload;
            if (pl_chunk_acquired->flag == OFS_FINAL_CHUNK_ARRIVED)
            {
                status = NOT_OK;
            }
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "Test_OFS_Callback  EV_OFS_CHUNK_ACQUIRED, [obj_tag] = [%u]", obj_tag));
            post = OK;
            break;
        }
        case EV_OFS_ACQUISITION_STOPPED:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "Test_OFS_Callback  EV_OFS_ACQUISITION_STOPPED, [obj_tag] = [%u]", obj_tag));
            post = OK;
            break;
        }
        default:
            status = NOT_OK;
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "Test_OFS_Callback  EV_OFS_INVALID_EVENT, [obj_tag] = [%u], [status] = [%d]",
                    obj_tag, status));
            break;

    }
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "Test_OFS_Callback , [obj_tag] = [%u], [status] = [%d]",
                    obj_tag, status));

    if(post == OK)
    {
        Test_OFS_SetUpdatedStatus(&obj_tag, status, event);
        CoreDroidSemPost();
        printf("SANKAR:  SEM POST %s, %s, %d\n", __FILE__, __FUNCTION__, __LINE__);
    }
}


/*****************************************************************************
 * Function Name: Test_OFS_SetUpdatedStatus
 *
 * Description  : To set the FLM handle and status to the global variable
 *
 * Param[in]    : handle - flm handle
 * Param[in]    : status - return status
 *
 * Return       : none
 *
 ****************************************************************************/
static void Test_OFS_SetUpdatedStatus(OBJ_TAG *obj_tag, STATUS status, ULONG event)
{
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "Test_OFS_SetUpdatedStatus, [obj_tag] = [%u], [status] = [%d], [event] = [%d]",
                    *obj_tag, status, event));

    /* set the FLM handle and status to the global variable */
    f_ofs_obj_tag = *obj_tag;
    f_ofs_event = event;
    f_ofs_status = status;
}

/*****************************************************************************
 * Function Name: Test_OFS_GetUpdatedStatus
 *
 * Description  : To get the FLM handle and status frm global variables in test
 *                case
 *
 * Param[in/out]: handle - flm handle
 * Param[in/out]: status - return status
 *
 * Return       : none
 *
 ****************************************************************************/
static void Test_OFS_GetUpdatedStatus(OBJ_TAG *obj_tag, const char * testcase_displayname, STATUS *status, ULONG *event)
{
DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "%s, Test_OFS_GetUpdatedStatus, [obj_tag] = [%u], [status] = [%d], [event] = [%d]",
                    testcase_displayname, f_ofs_obj_tag, f_ofs_status, f_ofs_event));

    /* get the FLM handle and status from global variables */

    *obj_tag = f_ofs_obj_tag;
    *status = f_ofs_status;
    *event = f_ofs_event;
}

/******************************************************************************
*
*  Function Name   : Test_OFS_APIOfsCreateObjectTag
*
*  Description     : Wrapper function to perform OFS object open.
*                    [steps]:
*                    1)Open object using APIOfsObjectOpen()
*                    2)Compare ofs_status and expected_error_status.
*
*  Parameters      : [IN] string testcase_displayname ==> Testcase name for
*                         display
*                    [IN] indx  ==> Index to object name and modes.
*                    [IN] obj_size  ==> ofs object size.
*                    [OUT] *obj_tag ==> pointer to reference of the obj_tag
*                          after the object is opened.
*                    [IN] expected_err_status ==> expected error status for
*                          comparision with the actual ofs_status.
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/
static STATUS Test_OFS_APIOfsCreateObjectTag(const char * testcase_displayname,
                                  USHORT indx,
                                  OBJ_TAG *obj_tag, OFSFNCLBK OFS_Callback,
                                  STATUS expected_err_status)
{
    STATUS ofs_status = OK;

    /*Opening an object */
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "%s, APIOfsCreateObjectTag called, [obj_tag] = [%u]",
                    testcase_displayname, *obj_tag));

    ofs_status = APIOfsCreateObjectTag(obj_tag, OFS_Callback);

    if(ofs_status != expected_err_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, " ",
        " %s, <<<<< APIOfsCreateObjectTag - FAILED >>>>> expected_error_status = [%u], [ofs_status] = [%u] ,[obj_tag]= [%u]",
          testcase_displayname, expected_err_status, ofs_status, *obj_tag));

        ofs_status = NOT_OK;
    }

    return (ofs_status);
}

/******************************************************************************
*
*  Function Name   : Test_OFS_APIOfsSetObjectProperty
*
*  Description     : Wrapper function to perform OFS object open.
*                    [steps]:
*                    1)Open object using APIOfsObjectOpen()
*                    2)Compare ofs_status and expected_error_status.
*
*  Parameters      : [IN] string testcase_displayname ==> Testcase name for
*                         display
*                    [IN] indx  ==> Index to object name and modes.
*                    [IN] obj_size  ==> ofs object size.
*                    [OUT] *obj_tag ==> pointer to reference of the obj_tag
*                          after the object is opened.
*                    [IN] expected_err_status ==> expected error status for
*                          comparision with the actual ofs_status.
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/
static STATUS Test_OFS_APIOfsSetObjectProperty(const char * testcase_displayname,
                                  USHORT indx,
                                  OBJ_TAG *obj_tag, OFS_OBJ_PROPERTY *obj_property,
                                  STATUS expected_err_status)
{
    STATUS ofs_status = OK;

    /*Opening an object */
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "%s, APIOfsSetObjectProperty called [obj_tag] = [%u]",
                    testcase_displayname, *obj_tag));

    ofs_status = APIOfsSetObjectProperty(*obj_tag, obj_property);

    if(ofs_status != expected_err_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, " ",
        " %s, <<<<< APIOfsSetObjectProperty - FAILED >>>>> expected_error_status = [%u], [ofs_status] = [%u] ,[obj_tag]= [%u]",
          testcase_displayname, expected_err_status, ofs_status, *obj_tag));

        ofs_status = NOT_OK;
    }

    return (ofs_status);
}

/******************************************************************************
*
*  Function Name   : Test_OFS_APIOfsGetObjectProperty
*
*  Description     : Wrapper function to perform OFS object open.
*                    [steps]:
*                    1)Open object using APIOfsObjectOpen()
*                    2)Compare ofs_status and expected_error_status.
*
*  Parameters      : [IN] string testcase_displayname ==> Testcase name for
*                         display
*                    [IN] indx  ==> Index to object name and modes.
*                    [IN] obj_size  ==> ofs object size.
*                    [OUT] *obj_tag ==> pointer to reference of the obj_tag
*                          after the object is opened.
*                    [IN] expected_err_status ==> expected error status for
*                          comparision with the actual ofs_status.
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/
static STATUS Test_OFS_APIOfsGetObjectProperty(const char * testcase_displayname,
                                  USHORT indx,
                                  OBJ_TAG *obj_tag, OFS_OBJ_PROPERTY *obj_property,
                                  STATUS expected_err_status)
{
    STATUS ofs_status = OK;

    /*Opening an object */
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "%s, APIOfsGetObjectProperty called [obj_tag] = [%u]",
                    testcase_displayname, *obj_tag));

    ofs_status = APIOfsGetObjectProperty(*obj_tag, obj_property);

    if(ofs_status != expected_err_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, " ",
        " %s, <<<<< APIOfsGetObjectProperty - FAILED >>>>> expected_error_status = [%u], [ofs_status] = [%u] ,[obj_tag]= [%u]",
          testcase_displayname, expected_err_status, ofs_status, *obj_tag));

        ofs_status = NOT_OK;
    }

    return (ofs_status);
}

/******************************************************************************
*
*  Function Name   : Test_OFS_ObjectOpenEx
*
*  Description     : Wrapper function to perform OFS object open.
*                    [steps]:
*                    1)Open object using APIOfsObjectOpenEx()
*                    2)Compare ofs_status and expected_error_status.
*
*  Parameters      : [IN] string testcase_displayname ==> Testcase name for
*                         display
*                    [IN] indx  ==> Index to object name and modes.
*                    [IN] obj_size  ==> ofs object size.
*                    [OUT] *obj_tag ==> pointer to reference of the obj_tag
*                          after the object is opened.
*                    [IN] expected_err_status ==> expected error status for
*                          comparision with the actual ofs_status.
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/
#if 0
static STATUS Test_OFS_ObjectOpenEx(const char *testcase_displayname,
                                  USHORT indx,
                                  ULONG obj_size,
                                  OBJ_TAG *obj_tag, OFSFNCLBK OFS_Callback,
                                  STATUS expected_err_status)
{
    STATUS ofs_status = OK;
    ULONG  event, obj_tag_tmp;

    /*Opening an object */
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "%s, APIOfsObjectOpenEx called, obj_name =[%s], [mode] = [%s], [obj_tag] = [%u]",
                    testcase_displayname,
                    g_test_ofs_tc_input_params[indx].object_name,
                    g_test_ofs_tc_input_params[indx].mode, *obj_tag));

    ofs_status = APIOfsObjectOpenEx( g_test_ofs_tc_input_params[indx].object_name,
                        g_test_ofs_tc_input_params[indx].mode, obj_size, *obj_tag, OFS_Callback);

    CoreDroidSemPend(TEST_OFS_SEM_OS_TIME_OUT_25_SEC);
    if(ofs_status != expected_err_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, " ",
        " %s, <<<<< APIOfsObjectOpen - FAILED >>>>> expected_error_status = [%u], [ofs_status] = [%u] ,[obj_tag]= [%u]",
          testcase_displayname, expected_err_status, ofs_status, *obj_tag));

        ofs_status = NOT_OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, " ",
        " APIOfsObjectOpen - FAILED >>>>>"));
#if 1
     while (TRUE)
     {

         CoreDroidSemPend(TEST_OFS_SEM_OS_TIME_OUT_25_SEC);

         DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, " ",
                    "CoreDroidSemPend <<<<< Test_OFS_ObjectOpenEx  >>>>>"));

            Test_OFS_GetUpdatedStatus(obj_tag, testcase_displayname, &ofs_status, &event);
            if(EV_OFS_OBJECT_ACQUIRED == event || EV_OFS_OBJECT_NOT_ACQUIRED == event)
            {
                if(EV_OFS_OBJECT_NOT_ACQUIRED == event)
                {
                   ofs_status = NOT_OK;
                }
             break;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, " ",
                    " %s, <<<<< Test_OFS_ObjectOpenEx  >>>>> [obj_tag]= [%u] , event : [%d]",
                    *obj_tag, event));
                continue;
            }
        }
    }
#endif

    return (ofs_status);
}

#else
static STATUS Test_OFS_ObjectOpenEx(const char * testcase_displayname,
                                  USHORT indx,
                                  ULONG obj_size,
                                  OBJ_TAG *obj_tag, OFSFNCLBK OFSSendClientEvent,
                                  STATUS expected_err_status)
{
    STATUS ofs_status = OK;
    ULONG  event, obj_tag_tmp;

    printf("Naveen %s, %s, %d\n", __FILE__, __FUNCTION__, __LINE__);
    /*Opening an object */
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "%s, APIOfsObjectOpenEx called, obj_name =[%s], [mode] = [%s], [obj_tag] = [%u]",
                    testcase_displayname,
                    g_test_ofs_tc_input_params[indx].object_name,
                    g_test_ofs_tc_input_params[indx].mode, *obj_tag));

    ofs_status = APIOfsObjectOpenEx( g_test_ofs_tc_input_params[indx].object_name,
                        g_test_ofs_tc_input_params[indx].mode, obj_size, *obj_tag, OFSSendClientEvent);
    printf("SANKAR:  SEM PEND%s, %s, %d\n", __FILE__, __FUNCTION__, __LINE__);

    CoreDroidSemPend(TEST_OFS_SEM_OS_TIME_OUT_25_SEC);


    if(ofs_status != expected_err_status)
    {
printf("SANKAR:  %s, %s, %d\n", __FILE__, __FUNCTION__, __LINE__);
        DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, " ",
        " %s, <<<<< APIOfsObjectOpenEx - FAILED >>>>> expected_error_status = [%u], [ofs_status] = [%u] ,[obj_tag]= [%u]",
          testcase_displayname, expected_err_status, ofs_status, *obj_tag));

        printf("Naveen %s, %s, %d\n", __FILE__, __FUNCTION__, __LINE__);
        ofs_status = NOT_OK;
    }
    else
    {
    Test_OFS_GetUpdatedStatus(&obj_tag_tmp, testcase_displayname, &ofs_status, &event);
printf("SANKAR:  %s, %s, %d\n", __FILE__, __FUNCTION__, __LINE__);
        if((EV_OFS_OBJECT_ACQUIRED == event && OK == ofs_status)||(EV_OFS_OBJ_RESPONSE_RECEIVED == event))
        {
            //CoreDroidSemPend(TEST_OFS_SEM_OS_TIME_OUT_25_SEC);
            //Test_OFS_GetUpdatedStatus(&obj_tag_tmp, testcase_displayname, &ofs_status, &event);
            //if(EV_OFS_OBJ_RESPONSE_RECEIVED == event || EV_OFS_OBJECT_ACQUIRED== event)
            {
               ofs_status = OK;
            }
        }
        else
        {
            ofs_status = NOT_OK;
        }
        printf("Naveen %s, %s, %d\n", __FILE__, __FUNCTION__, __LINE__);
    }
    printf("Naveen %s, %s, %d\n", __FILE__, __FUNCTION__, __LINE__);
    return (ofs_status);
}


#endif

/******************************************************************************
*
*  Function Name   : Test_OFS_ReadObjectHTTPScheme
*
*  Description     : Wrapper function to perform OFS object open.
*                    [steps]:
*                    1)Open object using APIOfsObjectOpenEx()
*                    2)Compare ofs_status and expected_error_status.
*
*  Parameters      : [IN] string testcase_displayname ==> Testcase name for
*                         display
*                    [IN] indx  ==> Index to object name and modes.
*                    [IN] obj_size  ==> ofs object size.
*                    [OUT] *obj_tag ==> pointer to reference of the obj_tag
*                          after the object is opened.
*                    [IN] expected_err_status ==> expected error status for
*                          comparision with the actual ofs_status.
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/
static STATUS Test_OFS_ReadObjectHTTPScheme(const char * testcase_displayname,
                                  USHORT indx,
                                  ULONG obj_size,
                                  OBJ_TAG *obj_tag,
                                  STATUS expected_err_status)
{
    STATUS ofs_status = OK;
    ULONG  event, obj_tag_tmp;
    UBYTE *buffer = (UBYTE *) malloc(obj_size * sizeof(char)); /*API_Pseudomalloc(obj_size);*/

    /*Opening an object */
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "%s, APIOfsReadObject called, [obj_tag] = [%u]",
                    testcase_displayname, *obj_tag));

    while (TRUE)
    {
        Test_OFS_GetUpdatedStatus(&obj_tag_tmp, testcase_displayname, &ofs_status, &event);
        if (event != EV_OFS_CHUNK_ACQUIRED)
        {
             break;
        }
        ofs_status = APIOfsReadObject(*obj_tag, buffer, obj_size);

        CoreDroidSemPend(TEST_OFS_SEM_OS_TIME_OUT_25_SEC);
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "%s, APIOfsReadObject called, [obj_tag] = [%u]",
                    testcase_displayname, *obj_tag));

        if(ofs_status != expected_err_status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, " ",
              " %s, <<<<< APIOfsReadObject - FAILED >>>>> expected_error_status = [%u], [ofs_status] = [%u] ,[obj_tag]= [%u]",
                                    testcase_displayname, expected_err_status, ofs_status, *obj_tag));

            ofs_status = NOT_OK;
            break;
        }
        else
        {
            Test_OFS_GetUpdatedStatus(&obj_tag_tmp, testcase_displayname, &ofs_status, &event);
            if(EV_OFS_CHUNK_ACQUIRED == event)
            {
                if (OK == ofs_status)
                {
                    continue;
                }
                ofs_status = OK;
                break;
            }
            else if(EV_OFS_OBJECT_ACQUIRED == event)
            {
                    ofs_status = OK;
                break;
            }
            else
            {
                ofs_status = NOT_OK;
                break;
            }
        }
    }
    return (ofs_status);
}

/******************************************************************************
*
*  Function Name   : Test_OFS_ObjectCloseEx
*
*  Description     : Wrapper function to perform OFS object close.
*                    [steps]:
*                    1)close the object using APIOfsObjectClose()
*                    2)Compare ofs_status and expected_error_status.
*
*  Parameters      : [IN] string testcase_displayname ==> Testcase name for display
*                    [IN] indx  ==> Index to object name and modes.
*                    [IN] obj_tag ==> obj_tag for reference to the object
*                    [IN] expected_err_status ==> expected error status for
*                         comparision with the actual ofs_status.
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/
static STATUS Test_OFS_ObjectCloseEx(const char * testcase_displayname,
                                   USHORT indx,
                                   OBJ_TAG obj_tag, OFSFNCLBK OFS_Callback,
                                   STATUS expected_err_status)
{
    STATUS ofs_status = OK;
    ULONG obj_tag_tmp;
    ULONG event = 0;
    printf("\n\nNaveen Test_OFS_ObjectOpenEx failed %s, %s, %d\n",
                __FILE__, __FUNCTION__, __LINE__);
    /* close object */
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, " ",
                    "%s, Test_OFS_ObjectCloseEx  -- APIOfsObjectCloseEx called, [obj_tag]:[%u]",
                    testcase_displayname,  obj_tag));

    ofs_status = APIOfsObjectCloseEx(obj_tag, OFS_Callback);
    CoreDroidSemPend(TEST_OFS_SEM_OS_TIME_OUT_25_SEC);

    if(ofs_status != expected_err_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, " ",
                    "%s, <<<<< APIOfsObjectCloseEx - FAILED >>>>> [expected_err_status][ofs_status][obj_tag]:[%u][%u][%u]",
                    testcase_displayname, expected_err_status, ofs_status,
                    obj_tag));

        ofs_status = NOT_OK;
    }
    else
    {
        Test_OFS_GetUpdatedStatus(&obj_tag_tmp, testcase_displayname, &ofs_status, &event);
        if(EV_OFS_OBJECT_CLOSE_SUCCESS == event)
        {
           ofs_status = OK;
        }
        else
        {
           DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, " ",
                    "%s, <<<<< APIOfsObjectCloseEx - FAILED >>>>> [expected_err_status][ofs_status][obj_tag]:[%u][%u][%u]",
                    testcase_displayname, expected_err_status, ofs_status,
                    obj_tag));
           ofs_status = NOT_OK;
        }
    }
    return ofs_status;
}



/* HTTP SHEME END */


/* GLOBAL FUNCTION IMPLEMENTATIONS */

/******************************************************************************
*
*  Function Name   : OFS_001_ObjCreateForDiffSchemesAndModes
*
*  Description     : Test to check object creation in RDWR,WRONLY modes
*                    for FFS and BFS
*                    [steps]:
*                    1. Create object  in  Read & Write mode using
*                       Test_OFS_ObjectOpen()
*                    2. Close the object using Test_OFS_ObjectClose()
*                    3. Delete the object using  Test_OFS_ObjectRemove()
*
*
*  Parameters      : [IN] USHORT indx ==> index to object shemes & modes
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/
STATUS OFS_001_ObjCreateForDiffSchemesAndModes(USHORT indx)
{
    STATUS      status      = NOT_OK;
    OBJ_TAG     obj_tag     = 0;

    /* OFS entry */
    Test_OFS_Entry("OFS_001_ObjCreateForDiffSchemesAndModes", indx);

    do
    {
        /* check for file existance. Open in read mode. If file is existing, close and remove file */
        if(Test_OFS_CheckForFileExistence("OFS_001", indx, TEST_OFS_OBJECT_SIZE_1MB,
                        &obj_tag) == NOT_OK)
        {
            break;
        }

        /* open object */
        if(Test_OFS_ObjectOpen("OFS_001", indx, TEST_OFS_OBJECT_SIZE_1MB,
                &obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* close object */
        if(Test_OFS_ObjectClose("OFS_001", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /*Remove object */
        if(Test_OFS_ObjectRemove("OFS_001", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        status = OK;
    }while(FALSE);

    if( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_001_ObjCreateForDiffSchemesAndModes", indx, status, OK);

    return (status);
}



/******************************************************************************
*
*  Function Name   : OFS_005_ObjOpenInRDOnlyForDiffSchemes
*
*  Precondition    : Object should exist before opening in ReadOnly
*
*  Description     : Test to check object open in RDONLY mode
*                    for FFS and BFS
*                    [steps]:
*                    1)Create an object using APIOfsObjectOpen()in RDWR mode
*                    2)Close an opject using  Test_OFS_ObjectClose()
*                    3)Open object using APIOfsObjectOpen()in RDONLY mode
*                    4)close the object using Test_OFS_ObjectClose()
*                    5)Delete the object using  Test_OFS_ObjectRemove()
*
*
*
*  Parameters      : [IN] USHORT indx ==> index to object schemes & modes
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/

STATUS OFS_005_ObjOpenInRDOnlyForDiffSchemes(USHORT indx)
{
STATUS    status                = NOT_OK;
OBJ_TAG   obj_tag               = 0;

    /* OFS ENTRY */
    Test_OFS_Entry("OFS_005_ObjOpenInRDOnlyForDiffSchemes", indx);

    do
    {
        /* check for file existance. Open in read mode. If file is existing, close and remove file */
        if(Test_OFS_CheckForFileExistence("OFS_005", indx, TEST_OFS_OBJECT_SIZE_1MB,
                        &obj_tag) == NOT_OK)
        {
            break;
        }
        
       /* Open Object */
        if(Test_OFS_ObjectOpen("OFS_005", indx, TEST_OFS_OBJECT_SIZE_1MB,
                &obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* close object */
        if(Test_OFS_ObjectClose("OFS_005", indx, obj_tag,
                             OK) == NOT_OK)
        {
            break;
        }

        /*set open mode as RDONLY*/
        g_test_ofs_tc_input_params[indx].mode = (UBYTE *)"r";

        /* Open object in read only mode */
        if(Test_OFS_ObjectOpen("OFS_005", indx, TEST_OFS_OBJECT_SIZE_1MB,
                &obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* close object */
        if(Test_OFS_ObjectClose("OFS_005", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /*Remove object */
        if(Test_OFS_ObjectRemove("OFS_005", indx, obj_tag,
                             OK) == NOT_OK)
        {
            break;
        }
        status = OK;

    }while(FALSE);

    if( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }

    /* OFS EXIT */
    Test_OFS_Exit("OFS_005_ObjOpenInRDOnlyForDiffSchemes", indx, status, OK);

    return (status);
}
/*******************************************************************************
*
*  Function Name        : OFS_007_ObjReadWriteInRDWRForDiffSchemes
*
*  Description          : Test to check object read & write in RDWR mode
*                             for FFS and BFS
*                           [steps]:
*                           1  Create an object using APIOfsObjectOpen()in RDWR
*                               mode
*                           2. Write data from write buffer to the FFS/BFS file
*                              using Test_OFS_ObjectWrite()
*                           3. Set the objecthandle to start of objectusing
*                              Test_OFS_ObjectOffsetSeek()
*                           4. Read data from buffer using Test_OFS_ObjectRead()
*                           5. Compare read & write data .
*                           6. close the object using Test_OFS_ObjectClose()
*                           7. Delete the object using Test_OFS_ObjectRemove()
*                           8. De-allocate buffer using APIFree() if buffer is
*                              allocated
*
*  Parameters           : [IN] USHORT indx ==> index to object schemes & modes
*
*  Returns              : STATUS - OK      - on SUCCESS
*                                  NOT_OK  - on FAILURE
*
*
******************************************************************************/
STATUS OFS_007_ObjReadWriteInRDWRForDiffSchemes(USHORT indx)
{
    STATUS          status                          = NOT_OK;
    ULONG           offset_value                    = 0;
    OBJ_TAG         obj_tag                         = 0;
    UBYTE           *read_buffer                    = NULL;
    UBYTE           *write_buffer                   = NULL;
    STATUS          write_buffer_allocation_status  = NOT_OK;
    STATUS          read_buffer_allocation_status   = NOT_OK;


    /* OFS ENTRY */
    Test_OFS_Entry("OFS_007_ObjReadWriteInRDWRForDiffSchemes", indx);

    do
    {
        /* check for file existance. Open in read mode. If file is existing, close and remove file */
        if(Test_OFS_CheckForFileExistence("OFS_007", indx, TEST_OFS_OBJECT_SIZE_1MB,
                        &obj_tag) == NOT_OK)
        {
            break;
        }
        
       /* Open Object */
        if(Test_OFS_ObjectOpen("OFS_007", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* Allocate write buffer */
        write_buffer = (UBYTE*) APIMalloc(TEST_OFS_OBJECT_SIZE_1KB);

        if(write_buffer == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OFS_007",
                "<<<<<APIMalloc for write buffer- Failed  >>>>> "));

            break;
        }
        /* Initialising buffer with zero values */
        memset( write_buffer, 0x00, TEST_OFS_OBJECT_SIZE_1KB);

        write_buffer_allocation_status = OK;

        /* Write object */
        if(Test_OFS_ObjectWrite("OFS_007", indx, TEST_OFS_OBJECT_SIZE_1KB,
                 obj_tag, write_buffer, OK) == NOT_OK)
        {
            break;
        }

        /* Object offset seek*/
        if(Test_OFS_ObjectOffsetSeek("OFS_007", offset_value, obj_tag,
                OK) == NOT_OK)
        {
            break;
        }

        /* Allocate read buffer */
        read_buffer = (UBYTE*) APIMalloc(TEST_OFS_OBJECT_SIZE_1KB);

        if(read_buffer == NULL)
        {

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OFS_007",
                "<<<<<APIMalloc for read buffer- Failed  >>>>> "));
            break;
        }
        /* Initialising buffer with zero values */
        memset( read_buffer, 0x00, TEST_OFS_OBJECT_SIZE_1KB);

        read_buffer_allocation_status = OK;

        /* Read  object */
        if(Test_OFS_ObjectRead("OFS_007", indx, TEST_OFS_OBJECT_SIZE_1KB,
                obj_tag, read_buffer, OK) == NOT_OK)
        {
            break;
        }

        /* Read write compare */
        if(Test_OFS_ObjectReadWriteCompare("OFS_007",
                TEST_OFS_OBJECT_SIZE_1KB, write_buffer, read_buffer, OK)
                == NOT_OK)
        {
            break;
        }

        /* close object */
        if(Test_OFS_ObjectClose("OFS_007", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /*Remove object */
        if(Test_OFS_ObjectRemove("OFS_007", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }
        status = OK;

    }while(FALSE);

    /* Deallocate read_buffer & write_buffer if buffer_flag is OK */
    if (write_buffer_allocation_status == OK)
    {
        APIFree(write_buffer);
    }

    if (read_buffer_allocation_status == OK)
    {
        APIFree(read_buffer);
    }

    if ( status != OK )
    {
        /* cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }

    /* OFS EXIT */
    Test_OFS_Exit("OFS_007_ObjReadWriteInRDWRForDiffSchemes", indx, status, OK);

    return (status);
}


/*******************************************************************************
*
*  Function Name     : OFS_009_ObjReadWriteInWRONLYForDiffSchemes
*
*  Description       : Test to check object read & write using WRONLY mode for
*                       FFS and BFS
*                       [Steps] :
*                       1. Create object in Write only mode using
*                          Test_OFS_ObjectOpen()
*                       2. Write data from write buffer to the FFS file using
*                          Test_OFS_ObjectWrite()
*                       3. Read data from buffer using Test_OFS_ObjectRead()
*                       4. Close the object using Test_OFS_ObjectClose()
*                       5. Delete the object using Test_OFS_ObjectRemove()
*                       6. De-allocate buffer using APIFree() if buffer is
*                          allocated
*
*  Parameters        : [IN] USHORT indx ==> index to object shemes & modes

*  Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK  - on FAILURE
*
******************************************************************************/
STATUS OFS_009_ObjReadWriteInWRONLYForDiffSchemes(USHORT indx)
{
    STATUS          status                          = NOT_OK;
    ULONG           offset_value                    = 0;
    OBJ_TAG         obj_tag                         = 0;
    UBYTE           *read_buffer                    = NULL;
    UBYTE           *write_buffer                   = NULL;
    STATUS          write_buffer_allocation_status  = NOT_OK;
    STATUS          read_buffer_allocation_status   = NOT_OK;


/* OFS ENTRY */
    Test_OFS_Entry("OFS_009_ObjReadWriteInWRONLY", indx);

    do
    {
        /* check for file existance. Open in read mode. If file is existing, close and remove file */
        if(Test_OFS_CheckForFileExistence("OFS_009", indx, TEST_OFS_OBJECT_SIZE_1MB,
                        &obj_tag) == NOT_OK)
        {
            break;
        }
        
       /* Open Object */
        if(Test_OFS_ObjectOpen("OFS_009", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /*  write buffer */
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "OFS_009",
                "APIMalloc called for write buffer"));

        write_buffer = (UBYTE *) APIMalloc(TEST_OFS_OBJECT_SIZE_1KB);

        if(write_buffer == NULL)
        {

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OFS_009",
                "<<<<<APIMalloc for write buffer- Failed  >>>>> "));

            break;
        }
        /* Initialising buffer with zero values */
        memset( write_buffer, 0x00, TEST_OFS_OBJECT_SIZE_1KB);

        write_buffer_allocation_status = OK;

        /* Write object */
        if(Test_OFS_ObjectWrite("OFS_009", indx, TEST_OFS_OBJECT_SIZE_1KB,
                 obj_tag, write_buffer, OK) == NOT_OK)

        {
            break;
        }

        /* Object offset seek*/
        if(Test_OFS_ObjectOffsetSeek("OFS_009",  offset_value, obj_tag,
                OK) == NOT_OK)
        {
            break;
        }

        /* Allocate read buffer */
        read_buffer = (UBYTE *) APIMalloc(TEST_OFS_OBJECT_SIZE_1KB);

        if(read_buffer == NULL)
        {

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OFS_009",
                "<<<<<APIMalloc for read buffer- Failed  >>>>> "));
            break;
        }
        /* Initialising buffer with zero values */
        memset( read_buffer, 0x00, TEST_OFS_OBJECT_SIZE_1KB);

        read_buffer_allocation_status = OK;

        /* Read  object */
        if(Test_OFS_ObjectRead("OFS_009", indx, TEST_OFS_OBJECT_SIZE_1KB,
                obj_tag, read_buffer, ERR_OFS_OBJECT_OPEN_INVALID_MODE)
                == NOT_OK)
        {
            break;
        }

        /* close object */
        if(Test_OFS_ObjectClose("OFS_009", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* Remove object */
        if(Test_OFS_ObjectRemove("OFS_009", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        status = OK;
    }while(FALSE);

    /* Deallocate read_buffer & write_buffer if buffer_flag is OK */
    if (write_buffer_allocation_status == OK)
    {
        APIFree(write_buffer);
    }
    if (read_buffer_allocation_status == OK)
    {
        APIFree(read_buffer);
    }

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }
    /* OFS EXIT */
    Test_OFS_Exit("OFS_009_ObjReadWriteInWRONLYForDiffSchemes",
                indx, status, OK);

    return (status);
}


/*******************************************************************************
*
*  Function Name     : OFS_011_ObjReadInRDONLYForDiffSchemes
*
*  Description       : Test to check object read & write using RDONLY mode for
*                       FFS and BFS
*                       [Steps] :
*                       1. Create object in write mode using Test_OFS_ObjectOpen()
*                       2. Write data from write buffer to the FFS file using
*                          Test_OFS_ObjectWrite()
*                       3. close the object using Test_OFS_ObjectClose()
*                       4. Open the object in read mode using Test_OFS_ObjectOpen()
*                       5. Read the data from read buffer using
*                          Test_OFS_ObjectRead()
*                       6. Compare read and write buffer.
*                       7. close the object using Test_OFS_ObjectClose()
*                       8. Delete the object  using Test_OFS_ObjectRemove()
*                       9. De-allocate buffer using APIFree() if buffer is
*                          allocated
*
*  Parameters        : [IN] USHORT indx ==> index to object shemes & modes

*  Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK  - on FAILURE
*
******************************************************************************/
STATUS OFS_011_ObjReadInRDONLYForDiffSchemes(USHORT indx)
{
    STATUS          status                          = NOT_OK;
    ULONG           offset_value                    = 0;
    OBJ_TAG         obj_tag                         = 0;
    UBYTE           *read_buffer                    = NULL;
    UBYTE           *write_buffer                   = NULL;
    STATUS          write_buffer_allocation_status  = NOT_OK;
    STATUS          read_buffer_allocation_status   = NOT_OK;

    /* OFS ENTRY */
    Test_OFS_Entry("OFS_011_ObjReadInRDONLYForDiffSchemes", indx);

    do
    {

        /* check for file existance. Open in read mode. If file is existing, close and remove file */
        if(Test_OFS_CheckForFileExistence("OFS_011", indx, TEST_OFS_OBJECT_SIZE_1MB,
                        &obj_tag) == NOT_OK)
        {
            break;
        }
        
       /* Open Object */
        if(Test_OFS_ObjectOpen("OFS_011", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* Allocate write buffer */
        write_buffer = (UBYTE *) APIMalloc(TEST_OFS_OBJECT_SIZE_1KB);

        if(write_buffer == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OFS_011",
                "<<<<<APIMalloc for write buffer- Failed  >>>>> "));

            break;
        }
        /* Initialising buffer with zero values */
        memset( write_buffer, 0x00, TEST_OFS_OBJECT_SIZE_1KB);

        write_buffer_allocation_status = OK;

        /* Write object */
        if(Test_OFS_ObjectWrite("OFS_011", indx, TEST_OFS_OBJECT_SIZE_1KB,
                 obj_tag, write_buffer, OK) == NOT_OK)
        {
            break;
        }

        /* close object */
        if(Test_OFS_ObjectClose("OFS_011", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /*set open mode as RDONLY*/
        g_test_ofs_tc_input_params[indx].mode = (UBYTE *)"r";

        /* Open object in read only mode */
        if(Test_OFS_ObjectOpen("OFS_011", indx, TEST_OFS_OBJECT_SIZE_1MB,
                &obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* Object offset seek*/
        if(Test_OFS_ObjectOffsetSeek("OFS_011", offset_value, obj_tag, OK)
                == NOT_OK)
        {
            break;
        }

        /* Allocate read buffer */
        read_buffer = (UBYTE *) APIMalloc(TEST_OFS_OBJECT_SIZE_1KB);

        if(read_buffer == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OFS_011",
                "<<<<<APIMalloc for read buffer- Failed  >>>>> "));
            break;
        }
        /* Initialising buffer with zero values */
        memset( read_buffer, 0x00, TEST_OFS_OBJECT_SIZE_1KB);

        read_buffer_allocation_status = OK;

        /* Read  object */
        if(Test_OFS_ObjectRead("OFS_011", indx,
                TEST_OFS_OBJECT_SIZE_1KB, obj_tag, read_buffer, OK) == NOT_OK)
        {
            break;
        }

        /* Read write compare */
        if(Test_OFS_ObjectReadWriteCompare("OFS_011",
                TEST_OFS_OBJECT_SIZE_1KB, write_buffer, read_buffer, OK)
                == NOT_OK)
        {
            break;
        }

        /* close object */
        if(Test_OFS_ObjectClose("OFS_011", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /*Remove object */
        if(Test_OFS_ObjectRemove("OFS_011", indx, obj_tag,
                           OK) == NOT_OK)

        {
            break;
        }
        status = OK;

    }while(FALSE);



    /* Deallocate read_buffer & write_buffer if buffer_flag is OK */
    if (write_buffer_allocation_status == OK)
    {
        APIFree(write_buffer);
    }
    if (read_buffer_allocation_status == OK)
    {
        APIFree(read_buffer);
    }

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }

    /* OFS EXIT */
    Test_OFS_Exit("OFS_011_ObjReadInRDONLYForDiffSchemes", indx, status, OK);

    return (status);
}

/*******************************************************************************
*
*   Function Name     : OFS_013_ObjWriteInRDOnlyForDiffSchemes
*
*   Description       : Testcase to check object write operation by opening the
*                       file in Read only mode for FFS and BFS
*                       [Steps] :
*                       1. Create object in write mode using Test_OFS_ObjectOpen()
*                       2. Close the object using Test_OFS_ObjectClose()
*                       3. Open the object in read only mode using
*                          Test_OFS_ObjectOpen()
*                       4. Write data from write buffer to the FFS file using
*                          Test_OFS_ObjectWrite()
*                       5. Close the object using Test_OFS_ObjectClose()
*                       6  Delete the object  using Test_OFS_ObjectRemove()
*                       7. De-allocate buffer using APIFree() if buffer is
*                          allocated
*
*   Parameters        : [IN] USHORT indx ==> index to object shemes & modes.

*   Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK   - on FAILURE
*
******************************************************************************/
STATUS OFS_013_ObjWriteInRDOnlyForDiffSchemes(USHORT indx)
{
    STATUS          status                          = NOT_OK;
    ULONG           offset_value                    = 0;
    OBJ_TAG         obj_tag                         = 0;
    UBYTE           *write_buffer                   = NULL;
    STATUS          write_buffer_allocation_status  = NOT_OK;

    /* OFS ENTRY */
    Test_OFS_Entry("OFS_013_ObjWriteInRDOnlyForDiffSchemes", indx);

    do
    {
        /* check for file existance. Open in read mode. If file is existing, close and remove file */
        if(Test_OFS_CheckForFileExistence("OFS_013", indx, TEST_OFS_OBJECT_SIZE_1MB,
                        &obj_tag) == NOT_OK)
        {
            break;
        }
        
        /* Open Object */
        if(Test_OFS_ObjectOpen("OFS_013", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, OK) == NOT_OK)
        {
            break;
        }

       /* close object */
        if(Test_OFS_ObjectClose("OFS_013", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /*set open mode as RDONLY*/
        g_test_ofs_tc_input_params[indx].mode = (UBYTE *)"r";

        /* Open object in read only mode */
        if(Test_OFS_ObjectOpen("OFS_013", indx, TEST_OFS_OBJECT_SIZE_1MB,
                &obj_tag, OK) == NOT_OK)
        {
            break;
        }

         /* Object offset seek*/
        if(Test_OFS_ObjectOffsetSeek("OFS_013",  offset_value, obj_tag,
                OK) == NOT_OK)
        {
            break;
        }

        /* Allocate write buffer */

        write_buffer = (UBYTE *) APIMalloc(TEST_OFS_OBJECT_SIZE_1KB);

        if(write_buffer == NULL)
        {

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OFS_013",
                "<<<<<APIMalloc for write buffer- Failed  >>>>> "));
            break;
        }
        /* Initialising buffer with zero values */
        memset( write_buffer, 0x00, TEST_OFS_OBJECT_SIZE_1KB);

        write_buffer_allocation_status = OK;

        /* Write object */
        if(Test_OFS_ObjectWrite("OFS_013", indx, TEST_OFS_OBJECT_SIZE_1KB,
                 obj_tag, write_buffer, ERR_OFS_OBJECT_OPEN_INVALID_MODE)
                 == NOT_OK)
        {
            break;
        }

        /* close object */
        if(Test_OFS_ObjectClose("OFS_013", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /*Remove object */
        if(Test_OFS_ObjectRemove("OFS_013", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }
        status = OK;

    }while(FALSE);

    /* Deallocate read_buffer if buffer_flag is OK */
    if (write_buffer_allocation_status == OK)
    {
        APIFree(write_buffer);
    }

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }

    /* OFS EXIT */
    Test_OFS_Exit("OFS_013_ObjWriteInRDOnlyForDiffSchemes", indx, status, OK);

    return (status);
}


/*******************************************************************************
*
*   Function Name     : OFS_015_OpenObjWhichIsOpenForDiffSchemes
*
*   Description       : Test to check Object open which is open for FFS and BFS
*                       [Steps] :
*                       1  Create an object using APIOfsObjectOpen()in RDWR mode
*                       2. Open an object which is already open using
*                          Test_OFS_ObjectOpen() in RDWR mode
*                       3. Close the object using Test_OFS_ObjectClose()
*                       4. Delete the object using  Test_OFS_ObjectRemove()
*
*   Parameters        : [IN] USHORT indx ==> index to object schemes & modes
*
*   Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK   - on FAILURE
*
******************************************************************************/
STATUS OFS_015_OpenObjWhichIsOpenForDiffSchemes(USHORT indx)
{

    STATUS    status                = NOT_OK;
    OBJ_TAG   obj_tag               = 0;

    /* OFS ENTRY */
    Test_OFS_Entry("OFS_015_OpenObjWhichIsOpenForDiffSchemes", indx);

    do
    {
        /* check for file existance. Open in read mode. If file is existing, close and remove file */
        if(Test_OFS_CheckForFileExistence("OFS_015", indx, TEST_OFS_OBJECT_SIZE_1KB,
                        &obj_tag) == NOT_OK)
        {
            break;
        }

        
       /* Open Object */
        if(Test_OFS_ObjectOpen("OFS_015", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* Open object again*/
        if(Test_OFS_ObjectOpen("OFS_015", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, ERR_OFS_OBJECT_IN_USE) == NOT_OK)
        {
            break;
        }

        /* close object */
        if(Test_OFS_ObjectClose("OFS_015", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /*Remove object */
        if(Test_OFS_ObjectRemove("OFS_015", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        status = OK;
    }while(FALSE);

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }

    /* OFS EXIT */
    Test_OFS_Exit("OFS_015_OpenObjWhichIsOpenForDiffSchemes", indx, status,
                OK);

    return (status);
}

/*******************************************************************************
*
*   Function Name     : OFS_017_OpenMaxFFSFiles
*
*   Description       : Test to check maximum Object open for FFS.
*                       [Steps] :
*                       1  Create more than20 objects (21)  using
*                          APIOfsObjectOpen()in RDWR mode
*                       2. Close all opened 20 objects using Test_OFS_ObjectClose()
*                       3. Delete all 20  objects using  Test_OFS_ObjectRemove()
*
*   Parameters        : [IN] ULONG  testcase id
*                       [OUT]ULONG  testcase id
*
*   Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK   - on FAILURE
*
******************************************************************************/
STATUS OFS_017_OpenMaxFFSFiles(USHORT indx)
{
    STATUS    ofs_status;
    STATUS    status                 = NOT_OK;
    OBJ_TAG   obj_tag[TEST_OFS_MAX_FILES_FFS + 1];
    ULONG     obj_size               = TEST_OFS_OBJECT_SIZE_1KB;
    UBYTE     file_count             = 0;
    UBYTE     open_count             = 0;
    UBYTE     *mode                  = (UBYTE *)"w+";
    UBYTE     obj_name[TEST_OFS_MAX_FILES_FFS + 1][40];

    /* OFS ENTRY */
    Test_OFS_Entry("OFS_017_OpenMaxFFSFiles", indx);

    for (file_count = 0; file_count <= TEST_OFS_MAX_FILES_FFS; file_count++)
    {
        sprintf((char *)obj_name[file_count],"ffs://testfile_max_%u.bin", file_count);

        ofs_status = APIOfsObjectOpen((UBYTE *)&obj_name[file_count],
                                        mode,
                                        obj_size,
                                        &obj_tag[file_count]);
        if (ofs_status != 0)
        {

            if((ofs_status == ERR_OFS_ERR_MAX_OPEN_FILES_REACHED) &&
                    (file_count == TEST_OFS_MAX_FILES_FFS))
            {

                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "OFS_017",
                "APIOfsObjectOpen returns FFS_ERR_MAX_OPEN_FILES_REACHED which is expected behavior, file_status:[%u]",
                ofs_status));
                open_count--;
                status = OK;
            }

            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "OFS_017",
                "APIOfsObjectOpen FAILED , ofs_status:[%u],obj_tag:[%u],object_name[%u]= [%s]",
                ofs_status, obj_tag[file_count], file_count ,
                obj_name[file_count]));
                open_count--;
            }
        }
        open_count++;
    }



    /*Close and Delete the Objects opened*/
    for (file_count = 0; file_count < open_count; file_count++)
    {
        ofs_status = APIOfsObjectClose(obj_tag[file_count]);

        if(ofs_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "OFS_017",
                "<<<<<APIOfsObjectClose -Failed>>>>>,ofs_status:[%u],obj_tag:[%u],object_name[%u]= [%s]",
                ofs_status, obj_tag[file_count], file_count ,
                obj_name[file_count]));
            status = NOT_OK;
        }

        ofs_status = APIOfsObjectRemove(obj_name[file_count]);

        if(ofs_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "OFS_017",
                "<<<<<APIOfsObjectRemove -Failed>>>>>,ofs_status:[%u],obj_tag:[%u],object_name[%u]= [%s]",
                ofs_status, obj_tag[file_count], file_count ,
                obj_name[file_count]));
            status = NOT_OK;
        }
    }


    /* OFS EXIT */
    Test_OFS_Exit("OFS_017_OpenMaxFFSFiles", indx, status, OK);

    return (status);
}
/*******************************************************************************
*
*   Function Name     : OFS_018_OpenMaxBFSFiles
*
*   Description       : Test to check maximum Object open for BFS.
*                       [Steps] :
*                       1  Create more than 100 objects (101)  using
*                          APIOfsObjectOpen()in RDWR mode
*                       2. Close all opened 100 objects using Test_OFS_ObjectClose()
*                       3. Delete all 100  objects using  Test_OFS_ObjectRemove()
*
*   Parameters        : [IN] USHORT indx ==> index to object schemes & modes
*
*   Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK   - on FAILURE
*
******************************************************************************/
STATUS OFS_018_OpenMaxBFSFiles(USHORT indx)
{


    STATUS    ofs_status;
    STATUS    status                 = NOT_OK;
    OBJ_TAG   obj_tag[BFS_MAX_NUM_FILES_PARTITION_B + 1];
    ULONG     obj_size               = TEST_OFS_OBJECT_SIZE_1KB;
    UBYTE     file_count             = 0;
    UBYTE     open_count             = 0;
    UBYTE     *mode                  = (UBYTE *)"w+";

    UBYTE     obj_name[BFS_MAX_NUM_FILES_PARTITION_B + 1][40];

    /* OFS ENTRY */
    Test_OFS_Entry("OFS_018_OpenMoreThan20BFSFiles", indx);



    for (file_count = 0; file_count <= BFS_MAX_NUM_FILES_PARTITION_B; file_count++)
    {
        sprintf((char *)obj_name[file_count],"bfs://b://testfile_max_%u.bin", file_count);

        ofs_status = APIOfsObjectOpen((UBYTE *)&obj_name[file_count],
                                mode, obj_size, &obj_tag[file_count]);

        if (ofs_status != 0)
        {
            if((ofs_status == ERR_OFS_ERR_MAX_OPEN_FILES_REACHED) &&
                    (file_count == BFS_MAX_NUM_FILES_PARTITION_B))
            {

                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "OFS_018",
                "APIOfsObjectOpen returns FFS_ERR_MAX_OPEN_FILES_REACHED which is expected behavior, file_status:[%u]",
                ofs_status));
                open_count--;
                status = OK;
            }

            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "OFS_018",
                "APIOfsObjectOpen FAILED , ofs_status:[%u],obj_tag:[%u],object_name[%u]= [%s]",
                ofs_status, obj_tag[file_count], file_count ,
                obj_name[file_count]));
            }
        }
        open_count++;
    }



    /*Close and Delete Objects opened*/
    for (file_count = 0; file_count < open_count; file_count++)
    {
        ofs_status = APIOfsObjectClose(obj_tag[file_count]);

        if(ofs_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "OFS_018",
                "<<<<<APIOfsObjectClose -Failed>>>>>, ofs_status:[%u],obj_tag:[%u],object_name[%u]= [%s]",
                ofs_status, obj_tag[file_count], file_count ,
                obj_name[file_count]));

            status = NOT_OK;
        }


        ofs_status = APIOfsObjectRemove(obj_name[file_count]);

        if(ofs_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "OFS_018",
                "<<<<<APIOfsObjectRemove -Failed>>>>>, ofs_status:[%u],obj_tag:[%u],object_name[%u]= [%s]",
                ofs_status, obj_tag[file_count], file_count ,
                obj_name[file_count]));

            status = NOT_OK;
        }
    }

    /* OFS EXIT */
    Test_OFS_Exit("OFS_018_OpenMoreThan20BFSFiles", indx, status, OK);

    return (status);
}


/*******************************************************************************
*
*   Function Name     : OFS_019_OpenObjectWithModeAsNullForDiffSchemes
*
*   Description       : Test to check Object open with filename as NULL in
*                       read write mode(W+) and write mode (W) for FFS and BFS.
*                       [Steps] :
*                       1)Testcase to check Object open with filename as NULL in
*                         read write mode(W+) .
*
*   Parameters        : [IN] USHORT indx ==> index to object schemes & modes
*
*   Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK   - on FAILURE
*
******************************************************************************/
STATUS OFS_019_OpenObjectbyPassingNullParameter(USHORT indx)
{
    STATUS      status      = OK;
    OBJ_TAG     obj_tag     = 0;

    Test_OFS_Entry("OFS_019_OpenObjectbyPassingNullParameter", indx);

    /* Open Object */
    if(Test_OFS_ObjectOpen("OFS_019", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, ERR_OFS_INVALID_PARAMETER) == NOT_OK)
    {
        status = NOT_OK;
    }

    /* OFS EXIT */
    Test_OFS_Exit("OFS_019_OpenObjectbyPassingNullParameter", indx, status, OK);

    return (status);
}

/*******************************************************************************
*
*   Function Name     : OFS_021_ReadObjBeforeWritingForFFS
*
*   Description       : Test to check Object read before writing for FFS file
*                       [Steps] :
*                       1  Create an object using APIOfsObjectOpen()in RDWR mode
*                       2. Read the objectusing Test_OFS_ObjectRead()
*                       3. Close the object using Test_OFS_ObjectClose()
*                       4. Delete the object using  Test_OFS_ObjectRemove()
*                       5. De-allocate buffer using APIFree() if buffer is
*                          allocated
*
*   Parameters        : [IN] USHORT indx ==> index to object schemes & modes
*
*   Returns           : STATUS - OK      - on SUCCESS
*                                NOT_OK  - on FAILURE
*
******************************************************************************/
STATUS OFS_021_ReadObjBeforeWritingForFFS(USHORT indx)
{
    STATUS          status                          = NOT_OK;
    OBJ_TAG         obj_tag                         = 0;
    UBYTE           *read_buffer                    = NULL;
    STATUS          read_buffer_allocation_status   = NOT_OK;

    /* OFS ENTRY */
    Test_OFS_Entry("OFS_021_ReadObjBeforeWritingForFFS", indx);

    do
    {

        /* check for file existance. Open in read mode. If file is existing, close and remove file */
        if(Test_OFS_CheckForFileExistence("OFS_021", indx, TEST_OFS_OBJECT_SIZE_1MB,
                        &obj_tag) == NOT_OK)
        {
            break;
        }
        
        /* Open Object */
        if(Test_OFS_ObjectOpen("OFS_021", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* Allocate read buffer */
        read_buffer = (UBYTE *) APIMalloc(TEST_OFS_OBJECT_SIZE_1KB);

        if(read_buffer == NULL)
        {

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OFS_021",
                "<<<<<APIMalloc for read buffer- Failed  >>>>> "));

            break;
        }
        /* Initialising buffer with zero values */
        memset( read_buffer, 0x00, TEST_OFS_OBJECT_SIZE_1KB);

        read_buffer_allocation_status = OK;

        /* Read  object */
        if(Test_OFS_ObjectRead("OFS_021", indx, TEST_OFS_OBJECT_SIZE_1KB,
                obj_tag, read_buffer, OK) == NOT_OK)
                /* Reads the junk values from the FSS file for the number of
                    bytes specified as memory is allocated statically for FSS
                    at the time of object creation */
        {
            break;
        }

        /* close object */
        if(Test_OFS_ObjectClose("OFS_021", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /*Remove object */
        if(Test_OFS_ObjectRemove("OFS_021", indx, obj_tag, OK) == NOT_OK)

        {
            break;
        }
        status = OK;

    }while(FALSE);

    /* OFS EXIT */
    Test_OFS_Exit("OFS_021_ReadObjBeforeWritingForFFS", indx, status, OK);

    /* Deallocate read_buffer if buffer is allocated */
    if (read_buffer_allocation_status == OK)
    {
        APIFree(read_buffer);
    }

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }
    return (status);
}


/*******************************************************************************
*
*   Function Name     : OFS_022_ReadObjBeforeWritingForBFS
*
*   Description       : Test to check Object read before writing for BFS file
*                       [Steps] :
*                       1  Create an object using APIOfsObjectOpen()in RDWR mode
*                       2. Read the objectusing Test_OFS_ObjectRead()
*                       3. Close the object using Test_OFS_ObjectClose()
*                       4. Delete the object using  Test_OFS_ObjectRemove()
*                       5. De-allocate buffer using APIFree() if buffer is
*                          allocated
*
*   Parameters        : [IN] USHORT indx ==> index to object schemes & modes
*
*   Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK   - on FAILURE
*
******************************************************************************/
STATUS OFS_022_ReadObjBeforeWritingForBFS(USHORT indx)
{
    STATUS          status                          = NOT_OK;
    OBJ_TAG         obj_tag                         = 0;
    UBYTE           *read_buffer                    = NULL;
    STATUS          read_buffer_allocation_status   = NOT_OK;

    /* OFS ENTRY */
    Test_OFS_Entry("OFS_022_ReadObjBeforeWritingForBFS", indx);

    do
    {

        /* check for file existance. Open in read mode. If file is existing, close and remove file */
        if(Test_OFS_CheckForFileExistence("OFS_022", indx, TEST_OFS_OBJECT_SIZE_1MB,
                        &obj_tag) == NOT_OK)
        {
            break;
        }
        
        /* Open Object */
        if(Test_OFS_ObjectOpen("OFS_022", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* Allocate read buffer */
        read_buffer = (UBYTE *) APIMalloc(TEST_OFS_OBJECT_SIZE_1KB);

        if(read_buffer == NULL)
        {

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OFS_022",
                "<<<<<APIMalloc for read buffer- Failed  >>>>> "));

            break;
        }
        /* Initialising buffer with zero values */
        memset( read_buffer, 0x00, TEST_OFS_OBJECT_SIZE_1KB);

        read_buffer_allocation_status = OK;

        /* Read  object */
        if(Test_OFS_ObjectRead("OFS_022", indx, TEST_OFS_OBJECT_SIZE_1KB,
                obj_tag, read_buffer, ERR_OFS_END_OF_FILE) == NOT_OK)
        {
            break;
        }

        /* close object */
        if(Test_OFS_ObjectClose("OFS_022", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /*Remove object */
        if(Test_OFS_ObjectRemove("OFS_022", indx, obj_tag, OK) == NOT_OK)

        {
            break;
        }
        status = OK;

    }while(FALSE);

    /* Deallocate read_buffer if buffer is allocated */
    if (read_buffer_allocation_status == OK)
    {
        APIFree(read_buffer);
    }

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }

    /* OFS EXIT */
    Test_OFS_Exit("OFS_022_ReadObjBeforeWritingForBFS", indx, status, OK);

    return (status);
}


/*******************************************************************************
*
*   Function Name     : OFS_023_WriteLengthFromOffsetWithInObjSizeForDiffSchemes
*
*   Description       : Testcase to check write data with offset value with in
*                       the object size and write length from offset specified
*                       is also with in the object size for FFS and BFS.
*                       [Steps] :
*                       1. Create a object in read & write  mode using
*                          Test_OFS_ObjectOpen()
*                       2. Seek offset less than object size using  using
*                          Test_OFS_ObjectOffsetSeek().
*                       3. Writing data from buffer  to the FFS file with  write
*                          length from offset specified is  with in the object
*                          size using Test_OFS_ObjectWrite().
*                       4. Seek offset less than object size using  using
*                          Test_OFS_ObjectOffsetSeek().
*                       5. Read data from the buffer using Test_OFS_ObjectRead()
*                       6. Compare Read and write buffer.
*                       7. Close the object using Test_OFS_ObjectClose()
*                       8. Delete the object using  Test_OFS_ObjectRemove()
*                       9. De-allocate buffer using APIFree() if memory is
*                          allocated
*
*   Parameters        : [IN] USHORT indx ==> index to object schemes & modes
*
*   Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK   - on FAILURE
*
******************************************************************************/
STATUS  OFS_023_WriteLengthFromOffsetWithInObjSizeForDiffSchemes(USHORT indx)
{
    STATUS          status                          = NOT_OK;
    ULONG           offset_value                    = 500;
    OBJ_TAG         obj_tag                         = 0;
    UBYTE           *read_buffer                    = NULL;
    UBYTE           *write_buffer                   = NULL;
    STATUS          write_buffer_allocation_status  = NOT_OK;
    STATUS          read_buffer_allocation_status   = NOT_OK;
    ULONG           read_length                     = 100;
    ULONG           write_length                    = 100;



    /* OFS ENTRY */
    Test_OFS_Entry("OFS_023_WriteLengthFromOffsetWithInObjSizeForDiffSchemes",
                indx);

    do
    {

        /* check for file existance. Open in read mode. If file is existing, close and remove file */
        if(Test_OFS_CheckForFileExistence("OFS_023", indx, TEST_OFS_OBJECT_SIZE_1MB,
                        &obj_tag) == NOT_OK)
        {
            break;
        }

       /* Open Object */
        if(Test_OFS_ObjectOpen("OFS_023", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, OK) == NOT_OK)
        {

            break;
        }

        /* Object offset seek*/
        if(Test_OFS_ObjectOffsetSeek("OFS_023", offset_value, obj_tag, OK)
                == NOT_OK)
        {
            break;
        }

        /* Allocate write buffer */
        write_buffer = (UBYTE *) APIMalloc(write_length);

        if(write_buffer == NULL)
        {

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OFS_023",
                "<<<<<APIMalloc for write buffer- Failed  >>>>> "));

            break;
        }
        /* Initialising buffer with zero values */
        memset( write_buffer, 0x00, write_length);

        write_buffer_allocation_status = OK;

        /* Write object */
        if(Test_OFS_ObjectWrite("OFS_023", indx,
                write_length, obj_tag, write_buffer, OK) == NOT_OK)

        {
            break;
        }

        /* Object offset seek*/
        if(Test_OFS_ObjectOffsetSeek("OFS_023", offset_value, obj_tag, OK)
                == NOT_OK)
        {
            break;
        }

        /* Allocate read buffer */
        read_buffer = (UBYTE *) APIMalloc(read_length);

        if(read_buffer == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OFS_023",
                "<<<<<APIMalloc for read buffer- Failed  >>>>> "));
            break;

        }
        /* Initialising buffer with zero values */
        memset( read_buffer, 0x00, read_length);

        read_buffer_allocation_status = OK;

        /* Read  object */
        if(Test_OFS_ObjectRead("OFS_023", indx,
                read_length, obj_tag, read_buffer, OK) == NOT_OK)

        {
            break;
        }

        /* Read write compare */
        if(Test_OFS_ObjectReadWriteCompare("OFS_023", read_length,
                write_buffer, read_buffer, OK) == NOT_OK)
        {
            break;
        }


        /* close object */
        if(Test_OFS_ObjectClose("OFS_023", indx, obj_tag, OK) == NOT_OK)
        {

            break;
        }

        /*Remove object */
        if(Test_OFS_ObjectRemove("OFS_023", indx, obj_tag,
                           OK) == NOT_OK)

        {
            break;
        }
        status = OK;

    }while(FALSE);

    /* Deallocate read_buffer & write_buffer if buffer is allocated */
    if (write_buffer_allocation_status == OK)
    {
        APIFree(write_buffer);
    }
    if (read_buffer_allocation_status == OK)
    {
        APIFree(read_buffer);
    }

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }

    /* OFS EXIT */
    Test_OFS_Exit("OFS_023_WriteLengthFromOffsetWithInObjSizeForDiffSchemes",
                indx, status, OK);

    return (status);
}

/*******************************************************************************
*
*   Function Name     : OFS_025_WriteLengthFromOffsetExceedingObjSizeForFFS
*
*   Description       : Testcase to check write data from offset value exceeding
*                       object size for FFS
*                       [Steps] :
*                       1. Create a object in read & write  mode using
*                          Test_OFS_ObjectOpen()
*                       2. Seek offset less than object size using  using
*                          Test_OFS_ObjectOffsetSeek().
*                       3. Writing data from buffer  to the FFS file with  write
*                          length from offset specified is  exceeding the object
*                          size using Test_OFS_ObjectWrite().
*                       4. Close the object using Test_OFS_ObjectClose()
*                       5. Delete the object using  Test_OFS_ObjectRemove()
*                       9. De-allocate buffer using APIFree() if memory is
*                          allocated
*
*   Parameters        : [IN] USHORT indx ==> index to object schemes & modes
*
*   Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK   - on FAILURE
*
******************************************************************************/


STATUS  OFS_025_WriteLengthFromOffsetExceedingObjSizeForFFS(USHORT indx)
{
    STATUS          status                          = NOT_OK;
    ULONG           offset_value                    = 500;
    OBJ_TAG         obj_tag                         = 0;
    UBYTE           *write_buffer                   = NULL;
    STATUS          write_buffer_allocation_status  = NOT_OK;
    ULONG           write_length                    = TEST_OFS_OBJECT_SIZE_1KB;



    /* OFS ENTRY */
    Test_OFS_Entry("OFS_025_WriteLengthFromOffsetExceedingObjSizeForFFS", indx);

    do
    {

    
    
        /* check for file existance. Open in read mode. If file is existing, close and remove file */
        if(Test_OFS_CheckForFileExistence("OFS_025", indx, TEST_OFS_OBJECT_SIZE_1MB,
                        &obj_tag) == NOT_OK)
        {
            break;
        }
        
       /* Open Object */
        if(Test_OFS_ObjectOpen("OFS_025", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* Object offset seek*/
        if(Test_OFS_ObjectOffsetSeek("OFS_025", offset_value, obj_tag, OK)
                == NOT_OK)
        {
            break;
        }

        /* Allocate write buffer */
        write_buffer = (UBYTE *) APIMalloc(write_length);

        if(write_buffer == NULL)
        {

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OFS_025",
                "<<<<<APIMalloc for write buffer- Failed  >>>>> "));

            break;
        }
        /* Initialising buffer with zero values */
        memset( write_buffer, 0x00, write_length);

        write_buffer_allocation_status = OK;

        /* Write object */
        if(Test_OFS_ObjectWrite("OFS_025", indx,
                write_length, obj_tag, write_buffer, ERR_OFS_END_OF_FILE) ==
                NOT_OK)

        {
            break;
        }

        /* close object */
        if(Test_OFS_ObjectClose("OFS_025", indx, obj_tag, OK) == NOT_OK)
        {

            break;
        }

        /*Remove object */
        if(Test_OFS_ObjectRemove("OFS_025", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }
        status = OK;

    }while(FALSE);

    /* Deallocate write_buffer if buffer is allocated */
    if (write_buffer_allocation_status == OK)
    {
        APIFree(write_buffer);
    }

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }

    /* OFS EXIT */
    Test_OFS_Exit("OFS_025_WriteLengthFromOffsetExceedingObjSizeForFFS",
                indx, status, OK);

    return (status);
}





/*******************************************************************************
*
*   Function Name     : OFS_026_WriteLengthFromOffsetExceedingObjSizeForBFS
*
*   Description       : Testcase to check write data with offset value with
*                       in the object size and write length from offset
*                       specified is  exceeding the object size for BFS  file.
*                       [Steps] :
*                       1. Create a object in read & write  mode using
*                          Test_OFS_ObjectOpen()
*                       2. Seek offset less than object size using  using
*                          Test_OFS_ObjectOffsetSeek().
*                       3. Writing data from buffer  to the FFS file with  write
*                          length from offset specified is  exceeding the object
*                          size using Test_OFS_ObjectWrite().
*                       4. Seek offset less than object size using  using
*                          Test_OFS_ObjectOffsetSeek().
*                       5. Read data from the buffer using
*                          Test_OFS_ObjectRead()
*                       6. Compare Read and write buffer.
*                       7. Close the object using Test_OFS_ObjectClose()
*                       8. Delete the object using  Test_OFS_ObjectRemove()
*                       9. De-allocate buffer using APIFree() if memory is
*                          allocated
*
*   Parameters        : [IN] USHORT indx ==> index to object schemes & modes
*                           ULONG  testcase id
*                       [OUT]ULONG  testcase id
*
*   Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK   - on FAILURE
*
******************************************************************************/


STATUS  OFS_026_WriteLengthFromOffsetExceedingObjSizeForBFS(USHORT indx)
{
    STATUS          status                          = NOT_OK;
    ULONG           offset_value                    = 500;
    OBJ_TAG         obj_tag                         = 0;
    UBYTE           *read_buffer                    = NULL;
    UBYTE           *write_buffer                   = NULL;
    STATUS          write_buffer_allocation_status  = NOT_OK;
    STATUS          read_buffer_allocation_status   = NOT_OK;
    ULONG           read_length                     =TEST_OFS_OBJECT_SIZE_1KB;
    ULONG           write_length                    =TEST_OFS_OBJECT_SIZE_1KB;

    /* OFS ENTRY */
    Test_OFS_Entry("OFS_026_WriteLengthFromOffsetExceedingObjSizeForBFS", indx);

    do
    {

        /* check for file existance. Open in read mode. If file is existing, close and remove file */
        if(Test_OFS_CheckForFileExistence("OFS_026", indx, TEST_OFS_OBJECT_SIZE_1MB,
                        &obj_tag) == NOT_OK)
        {
            break;
        }
        
       /* Open Object */
        if(Test_OFS_ObjectOpen("OFS_026", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* Object offset seek*/
        if(Test_OFS_ObjectOffsetSeek("OFS_026", offset_value, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* Allocate write buffer */
        write_buffer = (UBYTE *) APIMalloc(write_length);

        if(write_buffer == NULL)
        {

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OFS_026",
                "<<<<<APIMalloc for write buffer- Failed  >>>>> "));

            break;
        }
        /* Initialising buffer with zero values */
        memset( write_buffer, 0x00, write_length);

        write_buffer_allocation_status = OK;

        /* Write object */
        if(Test_OFS_ObjectWrite("OFS_026", indx,
                write_length, obj_tag, write_buffer, OK) == NOT_OK)
        {
            break;
        }

        /* Object offset seek*/
        if(Test_OFS_ObjectOffsetSeek("OFS_026", offset_value, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* Allocate read buffer */
        read_buffer = (UBYTE *) APIMalloc(read_length);

        if(read_buffer == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OFS_026",
                "<<<<<APIMalloc for read buffer- Failed  >>>>> "));

            break;
        }
        /* Initialising buffer with zero values */
        memset( read_buffer, 0x00, read_length);

        read_buffer_allocation_status = OK;

        /* Read  object */
        if(Test_OFS_ObjectRead("OFS_026", indx,
                read_length, obj_tag, read_buffer, OK) == NOT_OK)
        {
            break;
        }

        /* Read write compare */
        if(Test_OFS_ObjectReadWriteCompare("OFS_026", read_length,
                write_buffer, read_buffer, OK) == NOT_OK)
        {
            break;
        }

        /* close object */
        if(Test_OFS_ObjectClose("OFS_026", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /*Remove object */
        if(Test_OFS_ObjectRemove("OFS_026", indx, obj_tag,  OK) == NOT_OK)
        {
            break;
        }
        status = OK;

    }while(FALSE);

    /* Deallocate read_buffer & write_buffer if buffer is allocated */
    if (write_buffer_allocation_status == OK)
    {
        APIFree(write_buffer);
    }
    if (read_buffer_allocation_status == OK)
    {
        APIFree(read_buffer);
    }

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }

    /* OFS EXIT */
    Test_OFS_Exit("OFS_026_WriteLengthFromOffsetExceedingObjSizeForBFS",
                indx, status, OK);

    return (status);
}


/*******************************************************************************
*
*   Function Name     : OFS_027_WriteNonExistingFileForDiffSchemes
*
*   Description       : Testcase to check objectWrite to the non existing file
*                       for FFS and BFS
*                       [Steps] :
*                       1. Create a object in write only mode using
*                          Test_OFS_ObjectOpen()
*                       2. Write data to the buffer using Test_OFS_ObjectWrite()
*                       3. Close the object using Test_OFS_ObjectRemove()
*                       4. Delete using  Test_OFS_ObjectRemove()
*                       5. Write data using Test_OFS_ObjectWrite()
*                       6. Close the object using Test_OFS_ObjectClose()
*                       7. Delete the object using  Test_OFS_ObjectRemove()
*                       8. De-allocate buffer using APIFree() if memory is
*                          allocated
*
*   Parameters        : [IN] USHORT indx ==> index to object schemes & modes
*
*   Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK   - on FAILURE
*
******************************************************************************/

STATUS  OFS_027_WriteNonExistingFileForDiffSchemes(USHORT indx)
{
    STATUS          status                          = NOT_OK;
    OBJ_TAG         obj_tag                         = 0;
    UBYTE           *write_buffer                   = NULL;
    STATUS          write_buffer_allocation_status  = NOT_OK;

    /* OFS ENTRY */
    Test_OFS_Entry("OFS_027_WriteNonExistingFileForDiffSchemes", indx);

    do
    {

        /* check for file existance. Open in read mode. If file is existing, close and remove file */
        if(Test_OFS_CheckForFileExistence("OFS_027", indx, TEST_OFS_OBJECT_SIZE_1MB,
                        &obj_tag) == NOT_OK)
        {
            break;
        }
        
        /* Open Object */
        if(Test_OFS_ObjectOpen("OFS_027", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* close object */
        if(Test_OFS_ObjectClose("OFS_027", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /*Remove object */
        if(Test_OFS_ObjectRemove("OFS_027", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* Allocate write buffer */
        write_buffer = (UBYTE *) APIMalloc(TEST_OFS_OBJECT_SIZE_1KB);

        if(write_buffer == NULL)
        {

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OFS_027",
                "<<<<<APIMalloc for write buffer- Failed  >>>>> "));

            break;
        }
        /* Initialising buffer with zero values */
        memset( write_buffer, 0x00, TEST_OFS_OBJECT_SIZE_1KB);

        write_buffer_allocation_status = OK;

        /* Write object */
        if(Test_OFS_ObjectWrite("OFS_027", indx, TEST_OFS_OBJECT_SIZE_1KB,
                obj_tag, write_buffer, ERR_OFS_INVALID_OBJECT_TAG)== NOT_OK)
        {
            break;
        }
        status = OK;

    }while(FALSE);

    /* Deallocate write_buffer if buffer_flag is OK */
    if (write_buffer_allocation_status == OK)
    {
        APIFree(write_buffer);
    }

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }

    /* OFS EXIT */
    Test_OFS_Exit("OFS_027_WriteNonExistingFileForDiffSchemes", indx,
                status, OK);

    return (status);
}


/*******************************************************************************
*
*   Function Name     : OFS_029_DeleteNonExistingFileForFFS
*
*   Description       : Testcase to check deleting of a non existing or already
*                       deleted file for FFS
*                       [Steps] :
*                       1) Create an object using Test_OFS_ObjectOpen()
*                       2) Close the object using Test_OFS_ObjectClose()
*                       3) Remove or delete Object using
*                          Test_OFS_ObjectRemove()
*                       4) Again Remove or delete the same object using
*                          Test_OFS_ObjectRemove()
*
*
*   Parameters        : [IN] USHORT indx ==> index to object schemes & modes
*
*   Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK   - on FAILURE
*
******************************************************************************/

STATUS  OFS_029_DeleteNonExistingFileForFFS(USHORT indx)
{
    STATUS      status      = NOT_OK;
    OBJ_TAG     obj_tag     = 0;

    /* OFS entry */
    Test_OFS_Entry("OFS_029_DeleteNonExistingFileForFFS", indx);

    do
    {

        /* check for file existance. Open in read mode. If file is existing, close and remove file */
        if(Test_OFS_CheckForFileExistence("OFS_029", indx, TEST_OFS_OBJECT_SIZE_1MB,
                        &obj_tag) == NOT_OK)
        {
            break;
        }
        
        /* open object */
        if(Test_OFS_ObjectOpen("OFS_029", indx, TEST_OFS_OBJECT_SIZE_1MB,
                                              &obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* close object */
        if(Test_OFS_ObjectClose("OFS_029", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /*Remove object */
        if(Test_OFS_ObjectRemove("OFS_029", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /*Remove object */
        if(Test_OFS_ObjectRemove("OFS_029", indx, obj_tag,
                ERR_OFS_OBJECT_NOT_FOUND) == NOT_OK)
        {
            break;
        }

        status = OK;
    }while(FALSE);

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_029_DeleteNonExistingFileForFFS", indx, status, OK);

    return (status);
}


/*******************************************************************************
*
*   Function Name     : OFS_030_DeleteNonExistingFileForBFS
*
*   Description       : Testcase to check deleting of a non existing or already
*                       deleted object for BFS
*                       [Steps] :
*                       1) Create an object using Test_OFS_ObjectOpen()
*                       2) Close the object using Test_OFS_ObjectClose()
*                       3) Remove or delete Object using
*                          Test_OFS_ObjectRemove()
*                       4) Again Remove or delete the same object using
*                          Test_OFS_ObjectRemove()
*
*
*   Parameters        : [IN] USHORT indx ==> index to object schemes & modes
*
*   Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK   - on FAILURE
*
******************************************************************************/

STATUS  OFS_030_DeleteNonExistingFileForBFS(USHORT indx)
{
   STATUS       status      = NOT_OK;
    OBJ_TAG     obj_tag     = 0;

    /* OFS entry */
    Test_OFS_Entry("OFS_030_DeleteNonExistingFileForBFS", indx);

    do
    {

        /* check for file existance. Open in read mode. If file is existing, close and remove file */
        if(Test_OFS_CheckForFileExistence("OFS_030", indx, TEST_OFS_OBJECT_SIZE_1MB,
                        &obj_tag) == NOT_OK)
        {
            break;
        }
        
        /* open object */
        if(Test_OFS_ObjectOpen("OFS_030", indx, TEST_OFS_OBJECT_SIZE_1MB,
                                              &obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* close object */
        if(Test_OFS_ObjectClose("OFS_030", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /*Remove object */
        if(Test_OFS_ObjectRemove("OFS_030", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /*Remove object */
        if(Test_OFS_ObjectRemove("OFS_030", indx, obj_tag,
                ERR_OFS_INVALID_PARAMETER) == NOT_OK)
        {
            break;
        }

        status = OK;
    }while(FALSE);

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_030_DeleteNonExistingFileForBFS", indx, status, OK);

    return (status);
}


/*******************************************************************************
*
*   Function Name     : OFS_031_ReadNonExistingFileForDiffSchemes
*
*   Description       : Testcase to check object read to the non existing file
*                       for FFS and BFS
*                       [Steps] :
*                       1) Create an object using Test_OFS_ObjectOpen()
*                       2) Write data to the file Test_OFS_ObjectWrite()
*                       3) Close Object using Test_OFS_ObjectClose()
*                       4) Remove Object using Test_OFS_ObjectRemove()
*                       5) Read data from a non existing file using
*                          Test_OFS_ObjectRead()
*                       6) De-allocate the buffer using APIFree() if memory is
*                          allocated
*
*
*   Parameters        : [IN] USHORT indx ==> index to object schemes & modes
*
*   Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK   - on FAILURE
*
******************************************************************************/

STATUS  OFS_031_ReadNonExistingFileForDiffSchemes(USHORT indx)
{
   STATUS           status                          = NOT_OK;
    ULONG           offset_value                    = 0;
    OBJ_TAG         obj_tag                         = 0;
    UBYTE           *read_buffer                    = NULL;
    UBYTE           *write_buffer                   = NULL;
    STATUS          read_buffer_allocation_status   = NOT_OK;
    STATUS          write_buffer_allocation_status  = NOT_OK;

    /* OFS ENTRY */
    Test_OFS_Entry("OFS_031_ReadNonExistingFileForDiffSchemes", indx);

    do
    {
        /* check for file existance. Open in read mode. If file is existing, close and remove file */
        if(Test_OFS_CheckForFileExistence("OFS_031", indx, TEST_OFS_OBJECT_SIZE_1MB,
                        &obj_tag) == NOT_OK)
        {
            break;
        }
        
       /* Open Object */
        if(Test_OFS_ObjectOpen("OFS_031", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* Object offset seek*/
        if(Test_OFS_ObjectOffsetSeek("OFS_031", offset_value, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* Allocate write buffer */

        write_buffer = (UBYTE *) APIMalloc(TEST_OFS_OBJECT_SIZE_1KB);

        if(write_buffer == NULL)
        {

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OFS_031",
                "<<<<<APIMalloc for write buffer- Failed  >>>>> "));

            break;
        }
        /* Initialising buffer with zero values */
        memset( write_buffer, 0x00, TEST_OFS_OBJECT_SIZE_1KB);

        write_buffer_allocation_status = OK;

        /* Write object */
        if(Test_OFS_ObjectWrite("OFS_031", indx,
                TEST_OFS_OBJECT_SIZE_1KB, obj_tag, write_buffer, OK) == NOT_OK)

        {
            break;
        }

        /* close object */
        if(Test_OFS_ObjectClose("OFS_031", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /*Remove object */
        if(Test_OFS_ObjectRemove("OFS_031", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* Allocate read buffer */
        read_buffer = (UBYTE *) APIMalloc(TEST_OFS_OBJECT_SIZE_1KB);

        if(read_buffer == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OFS_031",
                "<<<<<APIMalloc for read buffer- Failed  >>>>> "));

            break;
        }
        /* Initialising buffer with zero values */
        memset( read_buffer, 0x00, TEST_OFS_OBJECT_SIZE_1KB);

        read_buffer_allocation_status = OK;

        /* Read  object */
        if(Test_OFS_ObjectRead("OFS_031", indx, TEST_OFS_OBJECT_SIZE_1KB,
                obj_tag, read_buffer, ERR_OFS_INVALID_OBJECT_TAG) == NOT_OK)
        {
            break;
        }
        status = OK;

    }while(FALSE);

    /* Deallocate read_buffer & write_buffer if buffer is allocated */
    if (write_buffer_allocation_status== OK)
    {
        APIFree(write_buffer);
    }
    if (read_buffer_allocation_status== OK)
    {
        APIFree(read_buffer);
    }

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }

    /* OFS EXIT */
    Test_OFS_Exit("OFS_031_ReadNonExistingFileForDiffSchemes", indx,
                status, OK);

    return (status);
}


/*******************************************************************************
*
*   Function Name     : OFS_033_DeleteFileNameNull
*
*   Description       : Testcase to delete object with file name as NULL for all
*                       schemes
*                       [Steps] :
*
*                       1) Remove Object with filename as NULL using
*                          Test_OFS_ObjectRemove()
*
*
*   Parameters        : [IN] USHORT indx ==> index to object schemes & modes
*                           ULONG  testcase id
*                       [OUT]ULONG  testcase id
*
*   Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK   - on FAILURE
*
******************************************************************************/

STATUS  OFS_033_DeleteFileNameNull(USHORT indx)
{

    STATUS      status      = OK;
    OBJ_TAG     obj_tag     = 0;

    /* OFS entry */
    Test_OFS_Entry("OFS_033_DeleteFileNameNull", indx);

    /*Remove object */
    if(Test_OFS_ObjectRemove("OFS_033", indx, obj_tag,
                ERR_OFS_INVALID_PARAMETER) == NOT_OK)
    {
        status = NOT_OK;
    }

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }

    /*OFS exit */
    Test_OFS_Exit("OFS_033_DeleteFileNameNull", indx, status, OK);

    return (status);
}


/*******************************************************************************
*
*   Function Name     : OFS_034_FilenameExceedsMaximumCharactersForDiffSchemes
*
*   Description       : Testcase to open object with file name  exceeding 255
*                       characters for FFS and 100 characters for BFS
*                       [Steps] :
*                       1) open the object with filename exceeding 255 characters
*
*
*   Parameters        : [IN] USHORT indx ==> index to object schemes & modes
*
*   Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK   - on FAILURE
*
******************************************************************************/

STATUS  OFS_034_FilenameExceedsMaximumCharactersForDiffSchemes(USHORT indx)
{
    STATUS      status      = OK;
    OBJ_TAG     obj_tag     = 0;

    /* OFS entry */
    Test_OFS_Entry("OFS_034_FilenameExceedsMaximumCharactersForDiffSchemes", indx);

    /* Open Object */
    if(Test_OFS_ObjectOpen("OFS_034", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, ERR_OFS_INVALID_PARAMETER) == NOT_OK)
    {
        status = NOT_OK;
    }

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }

    /*OFS exit */
    Test_OFS_Exit("OFS_034_FilenameExceedsMaximumCharactersForDiffSchemes",
                indx, status, OK);

    return (status);
}


/*******************************************************************************
*
*   Function Name     : OFS_036_FileInfoExistingFileForDiffSchemes
*
*   Description       : Testcase to get the file info of a existing file for FFS
*                       and BFS
*                       [Steps] :
*
*                       1) Create the object using Test_OFS_ObjectOpen()
*                       2) Get the object information using
*                           APIOfsGetObjectAttributes()
*                       3) Close the object using Test_OFS_ObjectClose()
*                       4) Remove the object using Test_OFS_ObjectRemove()
*
*
*   Parameters        : [IN] USHORT indx ==> index to object schemes & modes
*
*   Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK   - on FAILURE
*
******************************************************************************/

STATUS  OFS_036_FileInfoExistingFileForDiffSchemes(USHORT indx)
{

    OFS_OBJECT_ATTRIBUTES    get_obj_attributes;
    STATUS                   status                         = NOT_OK;
    OBJ_TAG                  obj_tag                        = 0;
    STATUS                   ofs_status                     = OK;
    ULONG                    obj_size                       = TEST_OFS_OBJECT_SIZE_1KB;
    UBYTE                    *write_buffer                  = NULL;
    STATUS                   write_buffer_allocation_status = NOT_OK;

    /* OFS entry */
    Test_OFS_Entry("OFS_036_FileInfoExistingFileForDiffSchemes", indx);

    do
    {

        /* check for file existance. Open in read mode. If file is existing, close and remove file */
        if(Test_OFS_CheckForFileExistence("OFS_036", indx, TEST_OFS_OBJECT_SIZE_1MB,
                        &obj_tag) == NOT_OK)
        {
            break;
        }
        /* open object */
        if(Test_OFS_ObjectOpen("OFS_036", indx, obj_size, &obj_tag, OK)
                == NOT_OK)
        {
            break;
        }

        /* Allocate write buffer */
        write_buffer = (UBYTE*) APIMalloc(obj_size);

        if(write_buffer == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OFS_036",
                "<<<<<APIMalloc for write buffer- Failed  >>>>> "));

            break;
        }
        /* Initialising buffer with zero values */
        memset( write_buffer, 0x00, obj_size);

        write_buffer_allocation_status = OK;

        /* Write object */
        if(Test_OFS_ObjectWrite("OFS_036", indx, TEST_OFS_OBJECT_SIZE_1KB,
                 obj_tag, write_buffer, OK) == NOT_OK)
        {
            break;
        }

        /* Get object file size info using APIOfsGetObjectAttributes*/
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "OFS_036",
                "APIOfsGetObjectAttributes Called, obj_tag:[%u]",
                obj_tag));

        ofs_status = APIOfsGetObjectAttributes(
                g_test_ofs_tc_input_params[indx].object_name, &get_obj_attributes);

        if (ofs_status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "OFS_036",
                "APIOfsGetObjectInformation - Failed, ofs_status:[%u]",
                ofs_status));
            break;
        }

        if(get_obj_attributes.object_size.data[0] != obj_size)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "OFS_036",
                "APIOfsGetObjectInformation - Failed, obj_tag:[%u],get_obj_attributes.object_size and obj_size :[%u] [%u]\n",
                obj_tag,get_obj_attributes.object_size.data[0], obj_size));
            break;
        }

        /* close object */
        if(Test_OFS_ObjectClose("OFS_036", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /*Remove object */
        if(Test_OFS_ObjectRemove("OFS_036", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        status = OK;
    }while(FALSE);

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }

    /* Deallocate write_buffer if buffer_flag is OK */
    if (write_buffer_allocation_status == OK)
    {
        APIFree(write_buffer);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_036_FileInfoExistingFileForDiffSchemes", indx,
                status, OK);

    return (status);
}



/*******************************************************************************
*
*   Function Name     : OFS_038_FileInfoDeletedFileForDiffSchemes
*
*   Description       : Testcase to get the file info of a non existing file for
*                       and BFS
*                       [Steps] :
*
*                       1) open the object using Test_OFS_ObjectOpen()
*                       2) Close the object using Test_OFS_ObjectClose()
*                       3) Remove the object using Test_OFS_ObjectRemove()
*                       4) Get the object information using
*                           APIOfsGetObjectAttributes()
*
*   Parameters        : [IN] USHORT indx ==> index to object schemes & modes
*
*   Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK   - on FAILURE
*
******************************************************************************/

STATUS  OFS_038_FileInfoDeletedFileForDiffSchemes(USHORT indx)
{

    ULONG                    obj_size                   = TEST_OFS_OBJECT_SIZE_1KB;
    OFS_OBJECT_ATTRIBUTES    get_obj_attributes;
    STATUS                   status                     = NOT_OK;
    OBJ_TAG                  obj_tag                    = 0;
    STATUS                   ofs_status                 = OK;

    /* OFS entry */
    Test_OFS_Entry("OFS_038_FileInfoDeletedFileForDiffSchemes", indx);

    do
    {
        /* check for file existance. Open in read mode. If file is existing, close and remove file */
        if(Test_OFS_CheckForFileExistence("OFS_038", indx, TEST_OFS_OBJECT_SIZE_1MB,
                        &obj_tag) == NOT_OK)
        {
            break;
        }
        /* open object */
        if(Test_OFS_ObjectOpen("OFS_038", indx, obj_size, &obj_tag, OK)
                == NOT_OK)
        {
            break;
        }

        /* close object */
        if(Test_OFS_ObjectClose("OFS_038", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /*Remove object */
        if(Test_OFS_ObjectRemove("OFS_038", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

         /* Getting Obj informatiion */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "OFS_038",
                "APIOfsGetObjectAttributes Called, obj_tag:[%u]",
                obj_tag));

        ofs_status = APIOfsGetObjectAttributes(
                g_test_ofs_tc_input_params[indx].object_name, &get_obj_attributes);

        if (ofs_status ==  ERR_OFS_OBJECT_NOT_FOUND)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "OFS_038",
                "APIOfsObjectWriteData returns ERR_OFS_OBJECT_NOT_FOUND which is expected behavior"));
        }
        else
        {

            DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                "OFS_038",
                "TestCase FAILED: return type doesn't match ERR_OFS_OBJECT_NOT_FOUND , ofs_status = [%u]",
                ofs_status));

                break;
        }
        status = OK;

    }while(FALSE);

    /* OFS exit */
    Test_OFS_Exit("OFS_038_FileInfoDeletedFileForDiffSchemes", indx,
                status, OK);

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }
    return (status);
}


/*******************************************************************************
*
*   Function Name     : OFS_040_Create_FileSize256MBForDiffSchemes
*
*   Description       : Testcase to check object creation with size 256MB for
*                       FFS and BFS
*                       [Steps] :
*                       1. Create object in read & write mode of object size
*                          256MB using Test_OFS_ObjectOpen()
*                       2. Close the object using Test_OFS_ObjectClose()
*                       3. Delete the object using Test_OFS_ObjectRemove()
*
*   Parameters        : [IN] USHORT indx ==> index to object schemes & modes
*
*   Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK   - on FAILURE
*
******************************************************************************/
STATUS OFS_040_Create_FileSize256MBForDiffSchemes(USHORT indx)
{
    STATUS      status      = NOT_OK;
    OBJ_TAG     obj_tag     = 0;

    /* OFS entry */
    Test_OFS_Entry("OFS_040_Create_FileSize256MBForDiffSchemes", indx);

    do
    {
        /* check for file existance. Open in read mode. If file is existing, close and remove file */
        if(Test_OFS_CheckForFileExistence("OFS_040", indx, TEST_OFS_OBJECT_SIZE_1MB,
                        &obj_tag) == NOT_OK)
        {
            break;
        }
        
        /* open object */
        if(Test_OFS_ObjectOpen("OFS_040", indx, TEST_OFS_OBJECT_SIZE_256MB,
                                              &obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* close object */
        if(Test_OFS_ObjectClose("OFS_040", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /*Remove object */
        if(Test_OFS_ObjectRemove("OFS_040", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        status = OK;
    }while(FALSE);

    /* OFS exit */
    Test_OFS_Exit("OFS_040_Create_FileSize256MBForDiffSchemes", indx,
                status, OK);

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }
    return (status);
}



/*******************************************************************************
*
*   Function Name     : OFS_042_OpenNonExistenceObj
*
*   Description       : Test to check Object open for Non Existance Object
*                       [Steps] :
*                       1) Open non existence object in read & write mode using
*                          Test_OFS_ObjectOpen()
*
*   Parameters        : [IN] USHORT indx ==> index to object schemes & modes
*
*   Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK   - on FAILURE
*
******************************************************************************/
STATUS OFS_042_OpenNonExistenceObj(USHORT indx)
{
    STATUS      status      = OK;
    OBJ_TAG     obj_tag     = 0;

    /* OFS entry */
    Test_OFS_Entry("OFS_042_OpenNonExistenceObj", indx);

    /* open object */
    if(Test_OFS_ObjectOpen("OFS_042",TEST_OFS_INVALID_INDX,
                TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, ERR_OFS_INVALID_PARAMETER) == NOT_OK)
    {
        status = NOT_OK;
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_042_OpenNonExistenceObj", indx, status, OK);

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }
    return (status);
}


/*******************************************************************************
*
*   Function Name     : OFS_043_WriteWithOffsetValueGreaterThanObjectSizeForFSS
*
*   Description       : Testcase to check write data with offset value greater
*                       than  object size  for FFS  file.
*                       [Steps] :
*                       1) Create an object in Read and Write Mode using
*                          Test_OFS_ObjectOpen()
*                       2) Seek offset  to the buffer with offset value greater
*                          than the size using Test_OFS_ObjectOffsetSeek()
*                       3) Close Object using Test_OFS_ObjectClose()
*                       4) Remove Object usng Test_OFS_ObjectRemove()
*
*   Parameters        : [IN] USHORT indx ==> index to object schemes & modes
*
*   Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK   - on FAILURE
*
******************************************************************************/


STATUS  OFS_043_WriteWithOffsetValueGreaterThanObjectSizeForFSS(USHORT indx)
{
    STATUS      status                          = NOT_OK;
    OBJ_TAG     obj_tag                         = 0;
    ULONG       offset_value                    = 1025;
    UBYTE       *write_buffer                   = NULL;
    STATUS      write_buffer_allocation_status  = NOT_OK;
    ULONG       write_length                    = 100;

    /* OFS entry */
    Test_OFS_Entry("OFS_043_WriteWithOffsetValueGreaterThanObjectSizeForFSS",
                indx);

    do
    {
        /* check for file existance. Open in read mode. If file is existing, close and remove file */
        if(Test_OFS_CheckForFileExistence("OFS_043", indx, TEST_OFS_OBJECT_SIZE_1MB,
                        &obj_tag) == NOT_OK)
        {
            break;
        }
        
        /* open object */
        if(Test_OFS_ObjectOpen("OFS_043", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, OK)
                == NOT_OK)
        {
            break;
        }
        /* Allocate write buffer */
        write_buffer = (UBYTE *) APIMalloc(write_length);

        if(write_buffer == NULL)
        {

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OFS_043",
                "<<<<<APIMalloc for write buffer- Failed  >>>>> "));

            break;
        }
        /* Initialising buffer with zero values */
        memset( write_buffer, 0x00, write_length);

        write_buffer_allocation_status = OK;

        /* Object offset seek shall return ERR_OFS_END_OF_FILE for FFS*/
        if(Test_OFS_ObjectOffsetSeek("OFS_043", offset_value, obj_tag,
                ERR_OFS_END_OF_FILE) == NOT_OK)
        {
            break;
        }

       /* close object */
        if(Test_OFS_ObjectClose("OFS_043", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /*Remove object */
        if(Test_OFS_ObjectRemove("OFS_043", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }
        status = OK;

    }while(FALSE);

    /* Deallocate write_buffer if buffer_flag is OK */
    if (write_buffer_allocation_status == OK)
    {
        APIFree(write_buffer);
    }

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_043_WriteWithOffsetValueGreaterThanObjectSizeForFSS",
                indx, status, OK);

    return (status);
}


/*******************************************************************************
*
*   Function Name     : OFS_044_WriteWithOffsetValueGreaterThanObjectSizeForBFS
*
*   Description       : Testcase to check write data with offset value greater
*                       than  object size  for BFS  file.
*                       [Steps] :
*                     1. Create a object in read & write  mode using
*                        Test_OFS_ObjectOpen()
*                     2. Seek offset greater than object size using
*                        Test_OFS_ObjectOffsetSeek()
*                     3. Writing data to the buffer with offset value greater
*                        than the size using  Test_OFS_ObjectWrite()
*                     4. Seek offset greater than object size using
*                        Test_OFS_ObjectOffsetSeek()
*                     5. Read data from the buffer using Test_OFS_ObjectRead()
*                     6. Compare Read and write buffer.
*                     7. Close the object.
*                     8. Delete the object.
*                     9. Deallocate the buffer using APIFree() if memory is
                         allocated
*
*   Parameters        : [IN] USHORT indx ==> index to object schemes & modes
*
*   Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK   - on FAILURE
*
******************************************************************************/


STATUS  OFS_044_WriteWithOffsetValueGreaterThanObjectSizeForBFS(USHORT indx)
{
    STATUS          status                          = NOT_OK;
    ULONG           offset_value                    = 1025;
    OBJ_TAG         obj_tag                         = 0;
    UBYTE           *read_buffer                    = NULL;
    UBYTE           *write_buffer                   = NULL;
    STATUS          write_buffer_allocation_status  = NOT_OK;
    STATUS          read_buffer_allocation_status   = NOT_OK;
    ULONG           read_length                     = TEST_OFS_OBJECT_SIZE_1KB;
    ULONG           write_length                    = TEST_OFS_OBJECT_SIZE_1KB;



    /* OFS ENTRY */
    Test_OFS_Entry("OFS_044_WriteWithOffsetValueGreaterThanObjectSizeForBFS",
                indx);

    do
    {
        /* check for file existance. Open in read mode. If file is existing, close and remove file */
        if(Test_OFS_CheckForFileExistence("OFS_044", indx, TEST_OFS_OBJECT_SIZE_1MB,
                        &obj_tag) == NOT_OK)
        {
            break;
        }
        
       /* Open Object */
        if(Test_OFS_ObjectOpen("OFS_044", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, OK) == NOT_OK)
        {

            break;
        }

        /* Object offset seek*/
        if(Test_OFS_ObjectOffsetSeek("OFS_044", offset_value, obj_tag, OK)
                == NOT_OK)
        {
            break;
        }

        /* Allocate write buffer */
        write_buffer = (UBYTE *) APIMalloc(write_length);

        if(write_buffer == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OFS_044",
                "<<<<<APIMalloc for write buffer- Failed  >>>>> "));

            break;
        }
        /* Initialising buffer with zero values */
        memset( write_buffer, 0x00, write_length);

        write_buffer_allocation_status = OK;

        /* Write object */
        if(Test_OFS_ObjectWrite("OFS_044", indx,
                write_length, obj_tag, write_buffer, OK) == NOT_OK)

        {
            break;
        }

        /* Object offset seek*/
        if(Test_OFS_ObjectOffsetSeek("OFS_044", offset_value, obj_tag, OK)
                == NOT_OK)
        {
            break;
        }

        /* Allocate read buffer */
        read_buffer = (UBYTE *) APIMalloc(read_length);

        if(read_buffer == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OFS_044",
                "<<<<<APIMalloc for read buffer- Failed  >>>>> "));

            break;
        }
        /* Initialising buffer with zero values */
        memset( read_buffer, 0x00, read_length);

        read_buffer_allocation_status = OK;

        /* Read  object */
        if(Test_OFS_ObjectRead("OFS_044", indx,
                read_length, obj_tag, read_buffer, OK) == NOT_OK)

        {
            break;
        }

        /* Read write compare */
        if(Test_OFS_ObjectReadWriteCompare("OFS_044", read_length,
                write_buffer, read_buffer, OK) == NOT_OK)
        {
            break;
        }


        /* close object */
        if(Test_OFS_ObjectClose("OFS_044", indx, obj_tag, OK) == NOT_OK)
        {

            break;
        }

        /*Remove object */
        if(Test_OFS_ObjectRemove("OFS_044", indx, obj_tag,  OK) == NOT_OK)
        {
            break;
        }
        status = OK;

    }while(FALSE);

    /* Deallocate read_buffer & write_buffer if buffer_flag is OK */
    if (write_buffer_allocation_status == OK)
    {
        APIFree(write_buffer);
    }
    if (read_buffer_allocation_status == OK)
    {
        APIFree(read_buffer);
    }

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }

    /* OFS EXIT */
    Test_OFS_Exit("OFS_044_WriteWithOffsetValueGreaterThanObjectSizeForBFS",
                indx, status, OK);

    return (status);
}



/*******************************************************************************
*
*   Function Name     : OFS_045_DeleteObjBeforeCloseForFFS
*
*   Description       : Testcase to check delete object before closing the
*                       object for FFS
*                       [Steps] :
*                       1) Open an object using Test_OFS_ObjectOpen()
*                       2) Remove the object using Test_OFS_ObjectRemove()
*
*   Parameters        : [IN] USHORT indx ==> index to object schemes & modes
*
*   Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK   - on FAILURE
*
******************************************************************************/
STATUS OFS_045_DeleteObjBeforeCloseForFFS(USHORT indx)
{

    STATUS      status      = NOT_OK;
    OBJ_TAG     obj_tag     = 0;

    /* OFS entry */
    Test_OFS_Entry("OFS_045_DeleteObjBeforeCloseForFFS", indx);

    do
    {
        /* check for file existance. Open in read mode. If file is existing, close and remove file */
        if(Test_OFS_CheckForFileExistence("OFS_045", indx, TEST_OFS_OBJECT_SIZE_1MB,
                        &obj_tag) == NOT_OK)
        {
            break;
        }
        
        /* open object */
        if(Test_OFS_ObjectOpen("OFS_045", indx, TEST_OFS_OBJECT_SIZE_1KB,
                                              &obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /*Remove object */
        if(Test_OFS_ObjectRemove("OFS_045", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }
        status = OK;

    }while(FALSE);

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_045_DeleteObjBeforeCloseForFFS", indx, status, OK);

    return (status);
}

/*******************************************************************************
*
*   Function Name     : OFS_046_DeleteObjBeforeCloseForBFS
*
*   Description       : Testcase to check delete object before closing the
*                       object for BFS
*                       [Steps] :
*                       1) Open an object using Test_OFS_ObjectOpen()
*                       2) Remove the object using Test_OFS_ObjectRemove()
*                       3) Close the object using Test_OFS_ObjectClose()
*                       4) Remove the object using Test_OFS_ObjectRemove()
*
*   Parameters        : [IN] USHORT indx ==> index to object schemes & modes
*
*   Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK   - on FAILURE
*
******************************************************************************/
STATUS OFS_046_DeleteObjBeforeCloseForBFS(USHORT indx)
{

    STATUS      status      = NOT_OK;
    OBJ_TAG     obj_tag     = 0;

    /* OFS entry */
    Test_OFS_Entry("OFS_046_DeleteObjBeforeCloseForBFS", indx);

    do
    {
        /* check for file existance. Open in read mode. If file is existing, close and remove file */
        if(Test_OFS_CheckForFileExistence("OFS_046", indx, TEST_OFS_OBJECT_SIZE_1MB,
                        &obj_tag) == NOT_OK)
        {
            break;
        }
        
        /* open object */
        if(Test_OFS_ObjectOpen("OFS_046", indx, TEST_OFS_OBJECT_SIZE_1KB,
                                              &obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /*Remove object */
        if(Test_OFS_ObjectRemove("OFS_046", indx, obj_tag,
                ERR_OFS_OBJECT_OPEN_INVALID_MODE) == NOT_OK)
        {
            break;
        }

        /* close object */
        if(Test_OFS_ObjectClose("OFS_046", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /*Remove object */
        if(Test_OFS_ObjectRemove("OFS_046", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }
        status = OK;

    }while(FALSE);

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_046_DeleteObjBeforeCloseForBFS", indx,
                status, OK);

    return (status);
}

/*******************************************************************************
*
*   Function Name     : OFS_047_CreateObjInvalidModesForFFS
*
*   Description       : Testcase to check object create in invalid mode (R & R+)
*                       for FFS.
*                       [Steps] :
*                       1) Create an object in invalid mode(R & R+) using
*                          Test_OFS_ObjectOpen()
*
*   Parameters        : [IN] USHORT indx ==> index to object schemes & modes
*
*   Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK   - on FAILURE
*
******************************************************************************/
STATUS OFS_047_CreateObjInvalidModesForFFS(USHORT indx)
{
    STATUS      status      = OK;
    OBJ_TAG     obj_tag     = 0;

    /* OFS entry */
    Test_OFS_Entry("OFS_047_CreateObjInvalidModesForFFS", indx);

    /* open object */
    if(Test_OFS_ObjectOpen("OFS_047", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, ERR_OFS_OBJECT_NOT_FOUND) == NOT_OK)
    {
        status = NOT_OK;
    }

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_047_CreateObjInvalidModesForFFS", indx, status, OK);

    return (status);
}

/*******************************************************************************
*
*   Function Name     : OFS_050_CreateObjInvalidModesForBFS
*
*   Description       : Testcase to check object create in invalid mode (R & R+)
*                       for BFS
*                       [Steps] :
*                       1) Create an object in invalid mode(R & R+) using
*                           Test_OFS_ObjectOpen()
*
*   Parameters        : [IN] USHORT indx ==> index to object schemes & modes
*                       ULONG  testcase id
*                       [OUT]ULONG  testcase id
*
*   Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK   - on FAILURE
*
******************************************************************************/
STATUS OFS_049_CreateObjInvalidModesForBFS(USHORT indx)
{
    STATUS      status      = OK;
    OBJ_TAG     obj_tag     = 0;

    /* OFS entry */
    Test_OFS_Entry("OFS_049_CreateObjInvalidModesForBFS", indx);

    /* open object */
    if(Test_OFS_ObjectOpen("OFS_049", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, ERR_OFS_OBJECT_OPEN_INVALID_MODE) == NOT_OK)
    {
        status = NOT_OK;
    }

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_049_CreateObjInvalidModesForBFS", indx, status, OK);

    return (status);
}

/*******************************************************************************
*
*   Function Name     : OFS_051_CreateObjWithoutPassingModeForFFS
*
*   Description       : Testcase to check objetc creation without mode for
*                       FFS.
*                       [Steps] :
*                       1) Create an object using Test_OFS_ObjectOpen()
*                          without passing mode
*
*   Parameters        : [IN] USHORT indx ==> index to object schemes & modes
*
*   Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK   - on FAILURE
*
******************************************************************************/
STATUS OFS_051_CreateObjWithoutPassingModeForFFS(USHORT indx)
{
    STATUS      status      = OK;
    OBJ_TAG     obj_tag     = 0;

    /* OFS entry */
    Test_OFS_Entry("OFS_051_CreateObjWithoutPassingModeForFFS", indx);

    /* open object */
    if(Test_OFS_ObjectOpen("OFS_051", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, ERR_OFS_OBJECT_OPEN_INVALID_MODE) == NOT_OK)
                
               
    {
        status = NOT_OK;
    }

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_051_CreateObjWithoutPassingModeForFFS", indx,
                status, OK);

    return (status);
}


/*******************************************************************************
*
*   Function Name     : OFS_052_CreateObjWithoutPassingModeForBFS
*
*   Description       : Testcase to check objetc creation without mode for
*                       BFS.
*                       [Steps] :
*                       1) Create an object using Test_OFS_ObjectOpen()
*                          without passing mode
*
*   Parameters        : [IN] USHORT indx ==> index to object schemes & modes
*
*   Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK   - on FAILURE
*
******************************************************************************/
STATUS OFS_052_CreateObjWithoutPassingModeForBFS(USHORT indx)
{
    STATUS      status      = OK;
    OBJ_TAG     obj_tag     = 0;

    /* OFS entry */
    Test_OFS_Entry("OFS_052_CreateObjWithoutPassingModeForBFS", indx);

    /* open object */
    if(Test_OFS_ObjectOpen("OFS_052", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, ERR_OFS_INVALID_PARAMETER) == NOT_OK)
                
               
    {
        status = NOT_OK;
    }

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_052_CreateObjWithoutPassingModeForBFS", indx,
                status, OK);

    return (status);
}



/*******************************************************************************
*
*   Function Name     : OFS_053_CreateObjwithoutFilename
*
*   Description       : Testcase to check object create an object in Read write
*                       mode without passing filename
*                       [Steps] :
*                       1) Create an object using Test_OFS_ObjectOpen()
*                          without passing object name
*                       2. Write data from write buffer to the FFS/BFS file
*                          using Test_OFS_ObjectWrite()
*
*   Parameters        : [IN] USHORT indx ==> index to object schemes & modes
*
*   Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK   - on FAILURE
*
******************************************************************************/
STATUS OFS_053_CreateObjwithoutFilename(USHORT indx)
{
    STATUS      status                          = NOT_OK;
    OBJ_TAG     obj_tag                         = 0;
    UBYTE       *write_buffer                   = NULL;
    STATUS      write_buffer_allocation_status  = NOT_OK;

    /* OFS entry */
    Test_OFS_Entry("OFS_053_CreateObjwithoutFilename", indx);
    do
    {
        /* open object */
        if(Test_OFS_ObjectOpen("OFS_053", indx, TEST_OFS_OBJECT_SIZE_1KB,
                    &obj_tag, OK)== NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "OFS_053",
                "Test_OFS_ObjectOpen failed "));
        }

        /* Allocate write buffer */
        write_buffer = (UBYTE*) APIMalloc(TEST_OFS_OBJECT_SIZE_1KB);

        if(write_buffer == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OFS_053",
                "<<<<<APIMalloc for write buffer- Failed  >>>>> "));

            break;
        }
        /* Initialising buffer with zero values */
        memset( write_buffer, 0x00, TEST_OFS_OBJECT_SIZE_1KB);

        write_buffer_allocation_status = OK;

        /* Write object */
        if(Test_OFS_ObjectWrite("OFS_053", indx, TEST_OFS_OBJECT_SIZE_1KB,
                 obj_tag, write_buffer, ERR_OFS_INVALID_OBJECT_TAG) == NOT_OK)
        {
            break;
        }
        status = OK;

    }while(FALSE);

    /* Deallocate write_buffer if buffer_flag is OK */
    if (write_buffer_allocation_status == OK)
    {
        APIFree(write_buffer);
    }

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_053_CreateObjwithoutFilename", indx, status, OK);

    return (status);
}
/*******************************************************************************
*
*   Function Name     : OFS_054_CreateObjwithExistingFilenameForFFS
*
*   Description       : Test to check create object with existing filename
*                       [Steps] :
*                       1) Create object using Test_OFS_ObjectOpen()
*                       2) Close object using Test_OFS_ObjectClose()
*                       3) Create object with the same existing filename using
*                          Test_OFS_ObjectOpen()
*                       4) Delete object using Core_Droid_OFSObjectDelete()
*
*   Parameters        : [IN] USHORT indx ==> index to object schemes & modes
*                           ULONG  testcase id
*                      [OUT]ULONG  testcase id
*
*   Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK   - on FAILURE
*
******************************************************************************/
STATUS OFS_054_CreateObjwithExistingFilenameForFFS(USHORT indx)
{
    STATUS      status      = NOT_OK;
    OBJ_TAG     obj_tag     = 0;

    /* OFS entry */
    Test_OFS_Entry("OFS_054_CreateObjwithExistingFilenameForFFS", indx);

    do
    {

        /* check for file existance. Open in read mode. If file is existing, close and remove file */
        if(Test_OFS_CheckForFileExistence("OFS_054", indx, TEST_OFS_OBJECT_SIZE_1MB,
                        &obj_tag) == NOT_OK)
        {
            break;
        }
        
        /* open object */
        if(Test_OFS_ObjectOpen("OFS_054", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* close object */
        if(Test_OFS_ObjectClose("OFS_054", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* open object */
        if(Test_OFS_ObjectOpen("OFS_054", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, OK) == NOT_OK)/* modified OFS main code to handle file open without throwing error */
        {
            break;
        }

        /*Remove object */
        if(Test_OFS_ObjectRemove("OFS_054", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        status = OK;
    }while(FALSE);

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_054_CreateObjwithExistingFilenameForFFS", indx,
                status, OK);

    return (status);
}

/*******************************************************************************
*
*   Function Name     : OFS_055_CreateObjwithExistingFilenameForBFS
*
*   Description       : Test to check create object with existing filename
*                       [Steps] :
*                       1) Create object using Test_OFS_ObjectOpen()
*                       2) Close object using Test_OFS_ObjectClose()
*                       3) Create object with the same existing filename using
*                          Test_OFS_ObjectOpen()
*                       4) Delete object using Core_Droid_OFSObjectDelete()
*
*   Parameters        : [IN] USHORT indx ==> index to object schemes & modes
*                           ULONG  testcase id
*                      [OUT]ULONG  testcase id
*
*   Returns           : STATUS - OK      - on SUCCESS
*                               NOT_OK   - on FAILURE
*
******************************************************************************/
STATUS OFS_055_CreateObjwithExistingFilenameForBFS(USHORT indx)
{
    STATUS      status      = NOT_OK;
    OBJ_TAG     obj_tag     = 0;

    /* OFS entry */
    Test_OFS_Entry("OFS_055_CreateObjwithExistingFilenameForBFS", indx);

    do
    {

        /* check for file existance. Open in read mode. If file is existing, close and remove file */
        if(Test_OFS_CheckForFileExistence("OFS_055", indx, TEST_OFS_OBJECT_SIZE_1MB,
                        &obj_tag) == NOT_OK)
        {
            break;
        }
        /* open object */
        if(Test_OFS_ObjectOpen("OFS_055", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* close object */
        if(Test_OFS_ObjectClose("OFS_055", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* open object */
        if(Test_OFS_ObjectOpen("OFS_055", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* close object */
        if(Test_OFS_ObjectClose("OFS_055", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /*Remove object */
        if(Test_OFS_ObjectRemove("OFS_055", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        status = OK;
    }while(FALSE);

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_055_CreateObjwithExistingFilenameForBFS", indx,
                status, OK);

    return (status);
}

/*******************************************************************************
*
*  Function Name        : OFS_056_ReadAfterStandbyForDiffSchemes
*
*  Description          : Test to check File read after going and coming out of
*                         standby mode for FFS and BFS.
*                           [steps]:
*                           1) Create object in  Read & Write mode using
*                              Test_OFS_ObjectOpen()
*                           2) Write data to the file from write buffer using
*                              Test_OFS_ObjectWrite()
*                           3) Send Standby API and wait for 15 seconds.
*                           4) Send Standby API again and wait for 10 seconds.
*                           5) Set the object handle to start of object
*                           6) Read data from buffer  using
*                              Test_OFS_ObjectRead()
*                           7) Compare read & write data
*                           8) Close the object using Test_OFS_ObjectClose()
*                           9) Remove the object using Test_OFS_ObjectRemove()
*                           10) De-allocate buffer using APIFree() if memory is
*                               allocated
*
*  Parameters           : [IN] USHORT indx ==> index to object schemes & modes
*
*  Returns              : STATUS - OK      - on SUCCESS
*                                  NOT_OK  - on FAILURE
*
*
******************************************************************************/
STATUS OFS_056_ReadAfterStandbyForDiffSchemes(USHORT indx)
{

    STATUS          status                          = NOT_OK;
    ULONG           offset_value                    = 0;
    OBJ_TAG         obj_tag                         = 0;
    UBYTE           *read_buffer                    = NULL;
    UBYTE           *write_buffer                   = NULL;
    STATUS          write_buffer_allocation_status  = NOT_OK;
    STATUS          read_buffer_allocation_status   = NOT_OK;
    STATUS          standby_status                  = NOT_OK;


    /* OFS ENTRY */
    Test_OFS_Entry("OFS_056_ReadAfterStandbyForDiffSchemes", indx);

    do
    {

        /* check for file existance. Open in read mode. If file is existing, close and remove file */
        if(Test_OFS_CheckForFileExistence("OFS_056", indx, TEST_OFS_OBJECT_SIZE_1MB,
                        &obj_tag) == NOT_OK)
        {
            break;
        }
        
       /* Open Object */
        if(Test_OFS_ObjectOpen("OFS_056", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* Object offset seek*/
        if(Test_OFS_ObjectOffsetSeek("OFS_056", offset_value, obj_tag, OK)
                == NOT_OK)
        {
            break;
        }

        /* Allocate write buffer */
        write_buffer = (UBYTE *) APIMalloc(TEST_OFS_OBJECT_SIZE_1KB);

        if(write_buffer == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OFS_056",
                "<<<<<APIMalloc for write buffer- Failed  >>>>> "));

            break;
        }
        /* Initialising buffer with zero values */
        memset( write_buffer, 0x00, TEST_OFS_OBJECT_SIZE_1KB);

        write_buffer_allocation_status = OK;

        /* Write object */
        if(Test_OFS_ObjectWrite("OFS_056", indx,
                TEST_OFS_OBJECT_SIZE_1KB, obj_tag, write_buffer, OK) == NOT_OK)

        {
            break;
        }

        /* Object offset seek*/
        if(Test_OFS_ObjectOffsetSeek("OFS_056", offset_value, obj_tag,
                OK) == NOT_OK)
        {
            break;
        }

        /* Going to Standby */

        DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                "OFS_056",
                "APISetStandby called-- Going to Standby--"));

        standby_status = APISetStandby(STANDBY_MODE);


        if (standby_status == NOT_OK)
        {
               DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "OFS_056",
                "APISetStandby -- Going to Standby-- Failed, standby_status: [%u]",
                standby_status));

               break;
        }

        /* Coming out of standby */

        DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                "OFS_056",
                "APISetStandby called-- Coming out of Standby --"));

        standby_status = APISetStandby(NORMAL_MODE);

        if (standby_status == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "OFS_056",
                "APISetStandby -- Coming out of Standby-- Failed, standby_status: [%u]",
                standby_status));

               break;
        }

        /* Allocate read buffer */
        read_buffer = (UBYTE *) APIMalloc(TEST_OFS_OBJECT_SIZE_1KB);

        if(read_buffer == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OFS_056",
                "<<<<<APIMalloc for read buffer- Failed  >>>>> "));

            break;

        }
        /* Initialising buffer with zero values */
        memset( read_buffer, 0x00, TEST_OFS_OBJECT_SIZE_1KB);

        read_buffer_allocation_status = OK;

        /* Read  object */
        if(Test_OFS_ObjectRead("OFS_056", indx,
                TEST_OFS_OBJECT_SIZE_1KB, obj_tag, read_buffer, OK) == NOT_OK)
        {
            break;
        }

        /* Read write compare */
        if(Test_OFS_ObjectReadWriteCompare("OFS_056",
                TEST_OFS_OBJECT_SIZE_1KB, write_buffer, read_buffer, OK)
                == NOT_OK)
        {
            break;
        }

        /* close object */
        if(Test_OFS_ObjectClose("OFS_056", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /*Remove object */
        if(Test_OFS_ObjectRemove("OFS_056", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }
    
        status = OK;

    }while(FALSE);

    /* Deallocate read_buffer & write_buffer if buffer is allocated */
    if (write_buffer_allocation_status == OK)
    {
        APIFree(write_buffer);
    }
    if (read_buffer_allocation_status == OK)
    {
        APIFree(read_buffer);
    }

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_056_ReadAfterStandbyForDiffSchemes", indx, status, OK);

    return (status);
}




/*******************************************************************************
*
*  Function Name        : OFS_058_ReadWriteInStandbyForDiffSchemes
*
*  Description          : Test to check File read & write in standby mode
*                         for FFS and BFS
*                           [steps]:
*                           1) Send Standby API and wait for 5 seconds.
*                           2) Open object in  Read & Write mode using
*                              Test_OFS_ObjectOpen()
*                           3) Write data to the file from write buffer using
*                              Test_OFS_ObjectOpen()
*                           4) Set the object handle to start of object
*                           5) Read data from buffer using
*                              Test_OFS_ObjectRead()
*                           6) Send Standby API again and wait for 5 seconds.
*                           7) Compare read & write data
*                           8) Close the object using Test_OFS_ObjectClose()
*                           9) Remove the object using
*                               Test_OFS_ObjectRemove()
*                           10) De-allocate buffer using APIFree() if memory is
*                               allocated
*
*  Parameters           : [IN] USHORT indx ==> index to object schemes & modes
*
*  Returns              : STATUS - OK      - on SUCCESS
*                                  NOT_OK  - on FAILURE
*
*
******************************************************************************/
STATUS OFS_058_ReadWriteInStandbyForDiffSchemes(USHORT indx)
{
    STATUS          status                          = NOT_OK;
    ULONG           offset_value                    = 0;
    OBJ_TAG         obj_tag                         = 0;
    UBYTE           *read_buffer                    = NULL;
    UBYTE           *write_buffer                   = NULL;
    STATUS          write_buffer_allocation_status  = NOT_OK;
    STATUS          read_buffer_allocation_status   = NOT_OK;
    STATUS          standby_status                  = NOT_OK;


    /* OFS ENTRY */
    Test_OFS_Entry("OFS_058_ReadWriteInStandbyForDiffSchemes", indx);

    do
    {
        /* Going to Standby */
        DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                "OFS_058",
                "APISetStandby called-- Going to Standby--"));

        standby_status = APISetStandby(STANDBY_MODE);


        if (standby_status == NOT_OK)
        {
               DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "OFS_058",
                "APISetStandby -- Going to Standby-- Failed, standby_status: [%u]",
                standby_status));

               break;
        }

        /* check for file existance. Open in read mode. If file is existing, close and remove file */
        if(Test_OFS_CheckForFileExistence("OFS_058", indx, TEST_OFS_OBJECT_SIZE_1MB,
                        &obj_tag) == NOT_OK)
        {
            break;
        }

       /* Open Object */
        if(Test_OFS_ObjectOpen("OFS_058", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* Object offset seek*/
        if(Test_OFS_ObjectOffsetSeek("OFS_058", offset_value, obj_tag, OK)
                == NOT_OK)
        {
            break;
        }

        /* Allocate write buffer */
        write_buffer = (UBYTE *) APIMalloc(TEST_OFS_OBJECT_SIZE_1KB);

        if(write_buffer == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OFS_058",
                "<<<<<APIMalloc for write buffer- Failed  >>>>> "));

            break;
        }
        /* Initialising buffer with zero values */
        memset( write_buffer, 0x00, TEST_OFS_OBJECT_SIZE_1KB);

        write_buffer_allocation_status = OK;

        /* Write object */
        if(Test_OFS_ObjectWrite("OFS_058", indx,
                TEST_OFS_OBJECT_SIZE_1KB, obj_tag, write_buffer, OK) == NOT_OK)

        {
            break;
        }

        /* Object offset seek*/
        if(Test_OFS_ObjectOffsetSeek("OFS_058", offset_value, obj_tag,
                OK) == NOT_OK)
        {
            break;
        }

        /* Allocate read buffer */
        read_buffer = (UBYTE *) APIMalloc(TEST_OFS_OBJECT_SIZE_1KB);

        if(read_buffer == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OFS_058",
                "<<<<<APIMalloc for read buffer- Failed  >>>>> "));

            break;

        }
        /* Initialising buffer with zero values */
        memset( read_buffer, 0x00, TEST_OFS_OBJECT_SIZE_1KB);

        read_buffer_allocation_status = OK;

        /* Read  object */
        if(Test_OFS_ObjectRead("OFS_058", indx,
                TEST_OFS_OBJECT_SIZE_1KB, obj_tag, read_buffer, OK) == NOT_OK)

        {
            break;
        }

        /* Coming out of standby */
        DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                "OFS_058",
                "APISetStandby called-- Coming out of Standby --"));

        standby_status = APISetStandby(NORMAL_MODE);


        if (standby_status == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "OFS_058",
                "APISetStandby -- Coming out of Standby-- Failed, standby_status: [%u]",
                standby_status));

               break;
        }

        /* Read write compare */
        if(Test_OFS_ObjectReadWriteCompare("OFS_058",
                TEST_OFS_OBJECT_SIZE_1KB, write_buffer, read_buffer, OK)
                == NOT_OK)
        {
            break;
        }


        /* close object */
        if(Test_OFS_ObjectClose("OFS_058", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /*Remove object */
        if(Test_OFS_ObjectRemove("OFS_058", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }
        status = OK;

    }while(FALSE);

    /* Deallocate read_buffer & write_buffer if buffer is allocated */
    if (write_buffer_allocation_status == OK)
    {
        APIFree(write_buffer);
    }
    if (read_buffer_allocation_status == OK)
    {
        APIFree(read_buffer);
    }

    if ( status != OK )
    {

        /* Coming out of standby */
        DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                "OFS_058",
                "APISetStandby called-- Coming out of Standby --"));

        standby_status = APISetStandby(NORMAL_MODE);


        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_058_ReadWriteInStandbyForDiffSchemes", indx, status, OK);

    return (status);
}



/*******************************************************************************
*
*  Function Name        : OFS_060_ReadAfterReopeningObjForDiffschemes
*
*  Description          : Testcase to check Read operation after reopening the
*                           file with data written on it for FFS and BFS
*                           [steps]:
*                           1  Create an object using Test_OFS_ObjectOpen()
*                              in RDWR mode
*                           2. Write data from write buffer to the FFS file using
*                              Test_OFS_ObjectWrite()
*                           3. close the object using Test_OFS_ObjectClose()
*                           4. Reopen an object using APIOfsObjectOpen()in RDWR
*                              mode using Test_OFS_ObjectOpen()
*                           5. Set the objecthandle to start of object using
*                              Test_OFS_ObjectOffsetSeek()
*                           6. Read data from buffer using Test_OFS_ObjectRead()
*                           7. Compare read & write data .
*                           8. close the object using Test_OFS_ObjectClose()
*                           9. Delete the object using Test_OFS_ObjectRemove()
*
*  Parameters           : [IN] USHORT indx ==> index to object schemes & modes

*  Returns              : STATUS - OK      - on SUCCESS
*                                  NOT_OK  - on FAILURE
*
*
******************************************************************************/
STATUS OFS_060_ReadAfterReopeningObjForDiffschemes(USHORT indx)
{
    STATUS          status                          = NOT_OK;
    ULONG           offset_value                    = 0;
    OBJ_TAG         obj_tag                         = 0;
    UBYTE           *read_buffer                    = NULL;
    UBYTE           *write_buffer                   = NULL;
    STATUS          write_buffer_allocation_status  = NOT_OK;
    STATUS          read_buffer_allocation_status   = NOT_OK;


    /* OFS ENTRY */
    Test_OFS_Entry("OFS_060_ReadAfterReopeningObjForDiffschemes", indx);

    do
    {
        /* check for file existance. Open in read mode. If file is existing, close and remove file */
        if(Test_OFS_CheckForFileExistence("OFS_060", indx, TEST_OFS_OBJECT_SIZE_1MB,
                        &obj_tag) == NOT_OK)
        {
            break;
        }

       /* Open Object */
        if(Test_OFS_ObjectOpen("OFS_060", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* Object offset seek*/
        if(Test_OFS_ObjectOffsetSeek("OFS_060", offset_value, obj_tag, OK)
                == NOT_OK)
        {
            break;
        }

        /* Allocate write buffer */
        write_buffer = (UBYTE *) APIMalloc(TEST_OFS_OBJECT_SIZE_1KB);

        if(write_buffer == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OFS_060",
                "<<<<<APIMalloc for write buffer- Failed  >>>>> "));

            break;
        }
        /* Initialising buffer with zero values */
        memset( write_buffer, 0x00, TEST_OFS_OBJECT_SIZE_1KB);

        write_buffer_allocation_status = OK;

        /* Write object */
        if(Test_OFS_ObjectWrite("OFS_060", indx,
                TEST_OFS_OBJECT_SIZE_1KB, obj_tag, write_buffer, OK) == NOT_OK)
        {
            break;
        }

        /* close object */
        if(Test_OFS_ObjectClose("OFS_060", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /* Rewriting the global array structure of index mode to 'R+' for reopening */
        g_test_ofs_tc_input_params[indx].mode = (UBYTE *)"R+";

        /* reopen Object */
        if(Test_OFS_ObjectOpen("OFS_060", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, OK) == NOT_OK)
        {
            break;
        }


        /* Object offset seek*/
        if(Test_OFS_ObjectOffsetSeek("OFS_060", offset_value, obj_tag,
                OK) == NOT_OK)
        {
            break;
        }

        /* Allocate read buffer */
        read_buffer = (UBYTE *) APIMalloc(TEST_OFS_OBJECT_SIZE_1KB);

        if(read_buffer == NULL)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "OFS_060",
                "<<<<<APIMalloc for read buffer- Failed  >>>>> "));

            break;

        }
        /* Initialising buffer with zero values */
        memset( read_buffer, 0x00, TEST_OFS_OBJECT_SIZE_1KB);

        read_buffer_allocation_status = OK;

        /* Read  object */
        if(Test_OFS_ObjectRead("OFS_060", indx,
                TEST_OFS_OBJECT_SIZE_1KB, obj_tag, read_buffer, OK) == NOT_OK)
        {
            break;
        }

        /* Read write compare */
        if(Test_OFS_ObjectReadWriteCompare("OFS_060",
                TEST_OFS_OBJECT_SIZE_1KB, write_buffer, read_buffer, OK)
                == NOT_OK)
        {
            break;
        }


        /* close object */
        if(Test_OFS_ObjectClose("OFS_060", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }

        /*Remove object */
        if(Test_OFS_ObjectRemove("OFS_060", indx, obj_tag, OK) == NOT_OK)
        {
            break;
        }
        status = OK;

    }while(FALSE);

    /* Deallocate read_buffer & write_buffer if buffer is allocated */
    if (write_buffer_allocation_status == OK)
    {
        APIFree(write_buffer);
    }
    if (read_buffer_allocation_status == OK)
    {
        APIFree(read_buffer);
    }

    if ( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
        APIOfsObjectRemove(g_test_ofs_tc_input_params[indx].object_name);
    }
    /* OFS exit */
    Test_OFS_Exit("OFS_060_ReadAfterReopeningObjForDiffschemes", indx,
                status, OK);

    return (status);
}


/*TEST CASES FOR HTTP SCHEME*/


/* HTTP SCHEME BEGIN */

/******************************************************************************
*
*  Function Name   : OFS_062_OpenStreamingDataForHTTPScheme
*
*  Description     : Test to check object creation in RDONLY modes
*                    for HTTP scheme
*                    [steps]:
*                    1. Create object  in  Read & Write mode using
*                       Test_OFS_ObjectOpen()
*                    2. Close the object using Test_OFS_ObjectClose()
*                    3. Delete the object using  Test_OFS_ObjectRemove()
*
*
*  Parameters      : [IN] USHORT indx ==> index to object shemes & modes
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/
STATUS OFS_062_OpenStreamingDataForHTTPScheme(USHORT indx)
{
    STATUS      status      = NOT_OK;
    OBJ_TAG     obj_tag     = 0;
    OFS_OBJ_PROPERTY obj_property;

    /* OFS entry */
    Test_OFS_Entry("OFS_062_OpenStreamingDataForHTTPScheme", indx);

    do
    {
        
        /* create object tag */
        if(Test_OFS_APIOfsCreateObjectTag("OFS_062", indx,  &obj_tag,
                Test_OFS_Callback, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

     Test_OFS_SetUpdatedStatus(&obj_tag, NOT_OK, 0);
        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_EXTRA_INFO;
        obj_property.property.obj_extra_info.client_provides_memory = TRUE;

        if(Test_OFS_APIOfsSetObjectProperty("OFS_062", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_TIMEOUT;
        obj_property.property.obj_timeout.timeout = 500;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_062", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_HTTP_RESPONSE_HEADER_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_062", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_CLOSE_NOTIFICATION_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_062", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_SOCKET_PARAMS;
        obj_property.property.ofs_http_socket_params.is_streaming_data = TRUE;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_062", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }


        /* open object */
        if(Test_OFS_ObjectOpen("OFS_062", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        /* close object
        if(Test_OFS_ObjectClose("OFS_062", indx, obj_tag, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }*/

        status = OK;
    }while(FALSE);

    if( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_062_OpenStreamingDataForHTTPScheme", indx, status, OK);

    return (status);
}



/******************************************************************************
*
*  Function Name   : OFS_063_OpenPosterDataForHTTPScheme
*
*  Description     : Test to check object creation in RDONLY modes
*                    for HTTP scheme
*                    [steps]:
*                    1. Create object  in  Read & Write mode using
*                       Test_OFS_ObjectOpen()
*                    2. Close the object using Test_OFS_ObjectClose()
*                    3. Delete the object using  Test_OFS_ObjectRemove()
*
*
*  Parameters      : [IN] USHORT indx ==> index to object shemes & modes
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/
STATUS OFS_063_OpenPosterDataForHTTPScheme(USHORT indx)
{
    STATUS      status      = OK;
    OBJ_TAG     obj_tag     = 0;
    OFS_OBJ_PROPERTY obj_property;

    /* OFS entry */
    Test_OFS_Entry("OFS_063_OpenexStreamingDataForHTTPScheme", indx);

    do
    {
        /* create object tag */
        if(Test_OFS_APIOfsCreateObjectTag("OFS_063", indx,  &obj_tag,
                Test_OFS_Callback, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

     Test_OFS_SetUpdatedStatus(&obj_tag, NOT_OK, 0);
        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_EXTRA_INFO;
        obj_property.property.obj_extra_info.client_provides_memory = FALSE;

        if(Test_OFS_APIOfsSetObjectProperty("OFS_063", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_TIMEOUT;
        obj_property.property.obj_timeout.timeout = 500;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_063", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_HTTP_RESPONSE_HEADER_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_063", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_CLOSE_NOTIFICATION_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_063", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_SOCKET_PARAMS;
        obj_property.property.ofs_http_socket_params.is_streaming_data = FALSE;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_063", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }


        /* open object */
        if(Test_OFS_ObjectOpen("OFS_063", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        /* close object
        if(Test_OFS_ObjectClose("OFS_063", indx, obj_tag, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }*/

        status = OK;
    }while(FALSE);

    if( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_063_OpenPosterDataForHTTPScheme", indx, status, OK);

    return (status);
}


/******************************************************************************
*
*  Function Name   : OFS_064_OpenexStreamingDataForHTTPScheme
*
*  Description     : Test to check object creation in RDONLY modes
*                    for HTTP scheme
*                    [steps]:
*                    1. Create object  in  Read & Write mode using
*                       Test_OFS_ObjectOpen()
*                    2. Close the object using Test_OFS_ObjectClose()
*                    3. Delete the object using  Test_OFS_ObjectRemove()
*
*
*  Parameters      : [IN] USHORT indx ==> index to object shemes & modes
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/
STATUS OFS_064_OpenexStreamingDataForHTTPScheme(USHORT indx)
{
    STATUS      status      = OK;
    OBJ_TAG     obj_tag     = 0;
    OFS_OBJ_PROPERTY obj_property;

    /* OFS entry */
    Test_OFS_Entry("OFS_064_OpenexStreamingDataForHTTPScheme", indx);

    do
    {
        /* create object tag */
        if(Test_OFS_APIOfsCreateObjectTag("OFS_064", indx,  &obj_tag,
                Test_OFS_Callback, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        Test_OFS_SetUpdatedStatus(&obj_tag, NOT_OK, 0);
     memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_EXTRA_INFO;
        obj_property.property.obj_extra_info.client_provides_memory = TRUE;

        if(Test_OFS_APIOfsSetObjectProperty("OFS_064", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_TIMEOUT;
        obj_property.property.obj_timeout.timeout = 500;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_064", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_HTTP_RESPONSE_HEADER_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_064", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_CLOSE_NOTIFICATION_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_064", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_SOCKET_PARAMS;
        obj_property.property.ofs_http_socket_params.is_streaming_data = TRUE;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_064", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }


        /* open object */
        if(Test_OFS_ObjectOpenEx("OFS_064", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, Test_OFS_Callback, OK) == NOT_OK)
        {
            printf("Naveen Test_OFS_ObjectOpenEx failed %s, %s, %d\n",
                __FILE__, __FUNCTION__, __LINE__);

            status = NOT_OK;
            break;
        }

        /* close object
        if(Test_OFS_ObjectCloseEx("OFS_064", indx, obj_tag, Test_OFS_Callback, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "Test_OFS_ObjectCloseEx Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }*/

        status = OK;
    }while(FALSE);

    if( status != OK )
    {
        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_064_OpenexStreamingDataForHTTPScheme", indx, status, OK);

    return (status);
}



/******************************************************************************
*
*  Function Name   : OFS_065_OpenexPosterDataForHTTPScheme
*
*  Description     : Test to check object creation in RDONLY modes
*                    for HTTP scheme
*                    [steps]:
*                    1. Create object  in  Read & Write mode using
*                       Test_OFS_ObjectOpen()
*                    2. Close the object using Test_OFS_ObjectClose()
*                    3. Delete the object using  Test_OFS_ObjectRemove()
*
*
*  Parameters      : [IN] USHORT indx ==> index to object shemes & modes
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/
STATUS OFS_065_OpenexPosterDataForHTTPScheme(USHORT indx)
{
    STATUS      status      = OK;
    OBJ_TAG     obj_tag     = 0;
    OFS_OBJ_PROPERTY obj_property;

    /* OFS entry */
    Test_OFS_Entry("OFS_065_OpenexPosterDataForHTTPScheme", indx);

    do
    {
        /* create object tag */
        if(Test_OFS_APIOfsCreateObjectTag("OFS_065", indx,  &obj_tag,
                Test_OFS_Callback, OK) == NOT_OK)
        {
            status = NOT_OK;
            printf("OFS_065_OpenexPosterDataForHTTPScheme: failed!!! L:%d",__LINE__);
            break;
        }

     Test_OFS_SetUpdatedStatus(&obj_tag, NOT_OK, 0);
        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_EXTRA_INFO;
        obj_property.property.obj_extra_info.client_provides_memory = FALSE;

        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            printf("OFS_065_OpenexPosterDataForHTTPScheme: failed!!! L:%d",__LINE__);
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_TIMEOUT;
        obj_property.property.obj_timeout.timeout = 500;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            printf("OFS_065_OpenexPosterDataForHTTPScheme: failed!!! L:%d",__LINE__);
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_HTTP_RESPONSE_HEADER_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            printf("OFS_065_OpenexPosterDataForHTTPScheme: failed!!! L:%d",__LINE__);

            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_CLOSE_NOTIFICATION_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            printf("OFS_065_OpenexPosterDataForHTTPScheme: failed!!! L:%d",__LINE__);

            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_SOCKET_PARAMS;
        obj_property.property.ofs_http_socket_params.is_streaming_data = FALSE;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            printf("OFS_065_OpenexPosterDataForHTTPScheme: failed!!! L:%d",__LINE__);

            break;
        }


        /* open object */
        if(Test_OFS_ObjectOpenEx("OFS_065", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, Test_OFS_Callback, OK) == NOT_OK)
        {
            printf("Naveen Test_OFS_ObjectOpenEx failed %s, %s, %d\n",
                __FILE__, __FUNCTION__, __LINE__);
            status = NOT_OK;
            break;
        }
#if 0
        /* close object */
        if(Test_OFS_ObjectCloseEx("OFS_065", indx, obj_tag, Test_OFS_Callback, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "Test_OFS_ObjectCloseEx Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            printf("OFS_065_OpenexPosterDataForHTTPScheme: failed!!! L:%d",__LINE__);
            break;
        }
#endif

        status = OK;
    }while(FALSE);

    if( status != OK )
    {
        printf("Naveen status != OK   APIOfsObjectClose called %s, %s, %d\n",
                __FILE__, __FUNCTION__, __LINE__);

        /*cleanup steps */
        Test_OFS_ObjectCloseEx("OFS_065", indx, obj_tag, Test_OFS_Callback, OK);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_065_OpenexPosterDataForHTTPScheme", indx, status, OK);

    return (status);
}

/******************************************************************************
*
*  Function Name   : OFS_066_GetContentLengthForHTTPScheme
*
*  Description     : Test to check object creation in RDONLY modes
*                    for HTTP scheme
*                    [steps]:
*                    1. Create object  in  Read & Write mode using
*                       Test_OFS_ObjectOpen()
*                    2. Close the object using Test_OFS_ObjectClose()
*                    3. Delete the object using  Test_OFS_ObjectRemove()
*
*
*  Parameters      : [IN] USHORT indx ==> index to object shemes & modes
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/
STATUS OFS_066_GetContentLengthForHTTPScheme(USHORT indx)
{
    STATUS      status      = OK;
    OBJ_TAG     obj_tag     = 0;
    OFS_OBJ_PROPERTY obj_property;
    UBYTE content_len_str[HTTP_CONTENT_LENGTH_STRING_LEN] = {0,};
    UBYTE content_len_hdr[] = "content-length";
    ULONG content_str_len = HTTP_CONTENT_LENGTH_STRING_LEN;
    ULONG content_len = 0;


    /* OFS entry */
    Test_OFS_Entry("OFS_065_OpenexPosterDataForHTTPScheme", indx);

    do
    {
        /* create object tag */
        if(Test_OFS_APIOfsCreateObjectTag("OFS_065", indx,  &obj_tag,
                Test_OFS_Callback, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

     Test_OFS_SetUpdatedStatus(&obj_tag, NOT_OK, 0);
        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_EXTRA_INFO;
        obj_property.property.obj_extra_info.client_provides_memory = FALSE;

        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_TIMEOUT;
        obj_property.property.obj_timeout.timeout = 500;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_HTTP_RESPONSE_HEADER_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_CLOSE_NOTIFICATION_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_SOCKET_PARAMS;
        obj_property.property.ofs_http_socket_params.is_streaming_data = FALSE;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }


        /* open object */
        if(Test_OFS_ObjectOpenEx("OFS_065", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, Test_OFS_Callback, OK) == NOT_OK)
        {
            printf("Naveen Test_OFS_ObjectOpenEx failed %s, %s, %d\n",
                __FILE__, __FUNCTION__, __LINE__);

            status = NOT_OK;
            break;
        }

        obj_property.type = OFS_HTTP_HEADER_ENTRY;
        obj_property.property.one_header_entry.entry = content_len_hdr;
        obj_property.property.one_header_entry.entry_length = strlen((char *)content_len_hdr);
        obj_property.property.one_header_entry.value_length = &content_str_len;
        obj_property.property.one_header_entry.value = content_len_str;


        if(Test_OFS_APIOfsGetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        content_len = atoi((const char *)content_len_str);

        /* close object
        if(Test_OFS_ObjectCloseEx("OFS_065", indx, obj_tag, Test_OFS_Callback, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "Test_OFS_ObjectCloseEx Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }*/
        CoreDroidSemPend(TEST_OFS_SEM_OS_TIME_OUT_25_SEC);

        status = OK;
    }while(FALSE);

    if( status != OK )
    {
        printf("Naveen status != OK   APIOfsObjectClose called %s, %s, %d\n",
                __FILE__, __FUNCTION__, __LINE__);

        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_066_GetContentLengthForHTTPScheme", indx, status, OK);

    return (status);
}




/******************************************************************************
*
*  Function Name   : OFS_067_ReadDataPosterDataForHTTPScheme
*
*  Description     : Test to check object creation in RDONLY modes
*                    for HTTP scheme
*                    [steps]:
*                    1. Create object  in  Read & Write mode using
*                       Test_OFS_ObjectOpen()
*                    2. Close the object using Test_OFS_ObjectClose()
*                    3. Delete the object using  Test_OFS_ObjectRemove()
*
*
*  Parameters      : [IN] USHORT indx ==> index to object shemes & modes
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/
STATUS OFS_067_ReadDataPosterDataForHTTPScheme(USHORT indx)
{
    STATUS      status      = OK;
    OBJ_TAG     obj_tag     = 0;
    OFS_OBJ_PROPERTY obj_property;
    UBYTE content_len_str[HTTP_CONTENT_LENGTH_STRING_LEN] = {0,};
    UBYTE content_len_hdr[] = "content-length";
    ULONG content_str_len = HTTP_CONTENT_LENGTH_STRING_LEN;
    ULONG content_len = 0;

    /* OFS entry */
    Test_OFS_Entry("OFS_067_ReadDataPosterDataForHTTPScheme", indx);

    do
    {
        /* create object tag */
        if(Test_OFS_APIOfsCreateObjectTag("OFS_065", indx,  &obj_tag,
                Test_OFS_Callback, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty called [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

     Test_OFS_SetUpdatedStatus(&obj_tag, NOT_OK, 0);
        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_EXTRA_INFO;
        obj_property.property.obj_extra_info.client_provides_memory = FALSE;

        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_TIMEOUT;
        obj_property.property.obj_timeout.timeout = 500;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_HTTP_RESPONSE_HEADER_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_CLOSE_NOTIFICATION_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_SOCKET_PARAMS;
        obj_property.property.ofs_http_socket_params.is_streaming_data = FALSE;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }


        /* open object */
        if(Test_OFS_ObjectOpenEx("OFS_065", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, Test_OFS_Callback, OK) == NOT_OK)
        {
            printf("Naveen Test_OFS_ObjectOpenEx failed %s, %s, %d\n",
                __FILE__, __FUNCTION__, __LINE__);

            status = NOT_OK;
            break;
        }

        obj_property.type = OFS_HTTP_HEADER_ENTRY;
        obj_property.property.one_header_entry.entry = content_len_hdr;
        obj_property.property.one_header_entry.entry_length = strlen((char *)content_len_hdr);
        obj_property.property.one_header_entry.value_length = &content_str_len;
        obj_property.property.one_header_entry.value = content_len_str;


        if(Test_OFS_APIOfsGetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        content_len = atoi((const char *)content_len_str);

        if(Test_OFS_ReadObjectHTTPScheme("OFS_065", indx, content_len,
                       &obj_tag, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        /* close object
        if(Test_OFS_ObjectCloseEx("OFS_065", indx, obj_tag, Test_OFS_Callback, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "Test_OFS_ObjectCloseEx Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }*/

        status = OK;
    }while(FALSE);

    if( status != OK )
    {
        printf("Naveen status != OK   APIOfsObjectClose called %s, %s, %d\n",
                __FILE__, __FUNCTION__, __LINE__);

        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_067_ReadDataPosterDataForHTTPScheme", indx, status, OK);

    return (status);
}

/******************************************************************************
*
*  Function Name   : OFS_068_ReadStreamingDataForHTTPScheme
*
*  Description     : Test to check object creation in RDONLY modes
*                    for HTTP scheme
*                    [steps]:
*                    1. Create object  in  Read & Write mode using
*                       Test_OFS_ObjectOpen()
*                    2. Close the object using Test_OFS_ObjectClose()
*                    3. Delete the object using  Test_OFS_ObjectRemove()
*
*
*  Parameters      : [IN] USHORT indx ==> index to object shemes & modes
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/
STATUS OFS_068_ReadStreamingDataForHTTPScheme(USHORT indx)
{
    STATUS      status      = OK;
    OBJ_TAG     obj_tag     = 0;
    OFS_OBJ_PROPERTY obj_property;
    UBYTE content_len_str[HTTP_CONTENT_LENGTH_STRING_LEN] = {0,};
    UBYTE content_len_hdr[] = "content-length";
    ULONG content_str_len = HTTP_CONTENT_LENGTH_STRING_LEN;
    ULONG content_len = 0;

    /* OFS entry */
    Test_OFS_Entry("OFS_068_ReadStreamingDataForHTTPScheme", indx);

    do
    {
        /* create object tag */
        if(Test_OFS_APIOfsCreateObjectTag("OFS_065", indx,  &obj_tag,
                Test_OFS_Callback, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

     Test_OFS_SetUpdatedStatus(&obj_tag, NOT_OK, 0);
        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_EXTRA_INFO;
        obj_property.property.obj_extra_info.client_provides_memory = FALSE;

        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_TIMEOUT;
        obj_property.property.obj_timeout.timeout = 500;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_HTTP_RESPONSE_HEADER_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_CLOSE_NOTIFICATION_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_SOCKET_PARAMS;
        obj_property.property.ofs_http_socket_params.is_streaming_data = FALSE;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }


        /* open object */
        if(Test_OFS_ObjectOpenEx("OFS_065", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, Test_OFS_Callback, OK) == NOT_OK)
        {
            printf("Naveen Test_OFS_ObjectOpenEx failed %s, %s, %d\n",
                __FILE__, __FUNCTION__, __LINE__);

            status = NOT_OK;
            break;
        }

        obj_property.type = OFS_HTTP_HEADER_ENTRY;
        obj_property.property.one_header_entry.entry = content_len_hdr;
        obj_property.property.one_header_entry.entry_length = strlen((char *)content_len_hdr);
        obj_property.property.one_header_entry.value_length = &content_str_len;
        obj_property.property.one_header_entry.value = content_len_str;


        if(Test_OFS_APIOfsGetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
        status = NOT_OK;
            break;
        }

        content_len = atoi((const char *)content_len_str);

        if(Test_OFS_ReadObjectHTTPScheme("OFS_065", indx, content_len,
                       &obj_tag, OK) == NOT_OK)
        {
        status = NOT_OK;
            break;
        }

        /* close object
        if(Test_OFS_ObjectCloseEx("OFS_065", indx, obj_tag, Test_OFS_Callback, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "Test_OFS_ObjectCloseEx Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }*/

        status = OK;
    }while(FALSE);

    if( status != OK )
    {
        printf("Naveen status != OK   APIOfsObjectClose called %s, %s, %d\n",
                __FILE__, __FUNCTION__, __LINE__);

        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_068_ReadStreamingDataForHTTPScheme", indx, status, OK);

    return (status);
}

/******************************************************************************
*
*  Function Name   : OFS_069_AutoRedirectionPosterForHTTPScheme
*  Description     : Test to check object creation in RDONLY modes
*                    for HTTP scheme
*                    [steps]:
*                    1. Create object  in  Read & Write mode using
*                       Test_OFS_ObjectOpen()
*                    2. Close the object using Test_OFS_ObjectClose()
*                    3. Delete the object using  Test_OFS_ObjectRemove()
*
*
*  Parameters      : [IN] USHORT indx ==> index to object shemes & modes
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/
STATUS OFS_069_AutoRedirectionPosterForHTTPScheme(USHORT indx)
{
    STATUS      status      = OK;
    OBJ_TAG     obj_tag     = 0;
    OFS_OBJ_PROPERTY obj_property;
    UBYTE content_len_str[HTTP_CONTENT_LENGTH_STRING_LEN] = {0,};
    UBYTE content_len_hdr[] = "content-length";
    ULONG content_str_len = HTTP_CONTENT_LENGTH_STRING_LEN;
    ULONG content_len = 0;

    /* OFS entry */
    Test_OFS_Entry("OFS_069_AutoRedirectionPosterForHTTPScheme", indx);

    do
    {
        /* create object tag */
        if(Test_OFS_APIOfsCreateObjectTag("OFS_065", indx,  &obj_tag,
                Test_OFS_Callback, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

     Test_OFS_SetUpdatedStatus(&obj_tag, NOT_OK, 0);
        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_EXTRA_INFO;
        obj_property.property.obj_extra_info.client_provides_memory = FALSE;

        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_TIMEOUT;
        obj_property.property.obj_timeout.timeout = 500;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_HTTP_RESPONSE_HEADER_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_CLOSE_NOTIFICATION_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_SOCKET_PARAMS;
        obj_property.property.ofs_http_socket_params.is_streaming_data = FALSE;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        /* open object */
        if(Test_OFS_ObjectOpenEx("OFS_065", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, Test_OFS_Callback, OK) == NOT_OK)
        {
            printf("Naveen Test_OFS_ObjectOpenEx failed %s, %s, %d\n",
                __FILE__, __FUNCTION__, __LINE__);

            status = NOT_OK;
            break;
        }

        obj_property.type = OFS_HTTP_HEADER_ENTRY;
        obj_property.property.one_header_entry.entry = content_len_hdr;
        obj_property.property.one_header_entry.entry_length = strlen((char *)content_len_hdr);
        obj_property.property.one_header_entry.value_length = &content_str_len;
        obj_property.property.one_header_entry.value = content_len_str;


        if(Test_OFS_APIOfsGetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        content_len = atoi((const char *)content_len_str);

        if(Test_OFS_ReadObjectHTTPScheme("OFS_065", indx, content_len,
                       &obj_tag, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        /* close object
        if(Test_OFS_ObjectCloseEx("OFS_065", indx, obj_tag, Test_OFS_Callback, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "Test_OFS_ObjectCloseEx Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }*/

        status = OK;
    }while(FALSE);

    if( status != OK )
    {
        printf("Naveen status != OK   APIOfsObjectClose called %s, %s, %d\n",
                __FILE__, __FUNCTION__, __LINE__);

        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_069_AutoRedirectionPosterForHTTPScheme", indx, status, OK);

    return (status);
}

/******************************************************************************
*
*  Function Name   : OFS_070_AutoRedirectionStreamingForHTTPScheme
*
*  Description     : Test to check object creation in RDONLY modes
*                    for HTTP scheme
*                    [steps]:
*                    1. Create object  in  Read & Write mode using
*                       Test_OFS_ObjectOpen()
*                    2. Close the object using Test_OFS_ObjectClose()
*                    3. Delete the object using  Test_OFS_ObjectRemove()
*
*
*  Parameters      : [IN] USHORT indx ==> index to object shemes & modes
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/
STATUS OFS_070_AutoRedirectionStreamingForHTTPScheme(USHORT indx)
{
    STATUS      status      = OK;
    OBJ_TAG     obj_tag     = 0;
    OFS_OBJ_PROPERTY obj_property;
    UBYTE content_len_str[HTTP_CONTENT_LENGTH_STRING_LEN] = {0,};
    UBYTE content_len_hdr[] = "content-length";
    ULONG content_str_len = HTTP_CONTENT_LENGTH_STRING_LEN;
    ULONG content_len = 0;

    /* OFS entry */
    Test_OFS_Entry("OFS_070_AutoRedirectionStreamingForHTTPScheme", indx);

    do
    {
        /* create object tag */
        if(Test_OFS_APIOfsCreateObjectTag("OFS_065", indx,  &obj_tag,
                Test_OFS_Callback, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

     Test_OFS_SetUpdatedStatus(&obj_tag, NOT_OK, 0);
        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_EXTRA_INFO;
        obj_property.property.obj_extra_info.client_provides_memory = FALSE;

        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_TIMEOUT;
        obj_property.property.obj_timeout.timeout = 500;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_HTTP_RESPONSE_HEADER_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_CLOSE_NOTIFICATION_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_SOCKET_PARAMS;
        obj_property.property.ofs_http_socket_params.is_streaming_data = FALSE;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }


        /* open object */
        if(Test_OFS_ObjectOpenEx("OFS_065", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, Test_OFS_Callback, OK) == NOT_OK)
        {
            printf("Naveen Test_OFS_ObjectOpenEx failed %s, %s, %d\n",
                __FILE__, __FUNCTION__, __LINE__);

            status = NOT_OK;
            break;
        }

        obj_property.type = OFS_HTTP_HEADER_ENTRY;
        obj_property.property.one_header_entry.entry = content_len_hdr;
        obj_property.property.one_header_entry.entry_length = strlen((char *)content_len_hdr);
        obj_property.property.one_header_entry.value_length = &content_str_len;
        obj_property.property.one_header_entry.value = content_len_str;


        if(Test_OFS_APIOfsGetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        content_len = atoi((const char *)content_len_str);

        if(Test_OFS_ReadObjectHTTPScheme("OFS_065", indx, content_len,
                       &obj_tag, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        /* close object
        if(Test_OFS_ObjectCloseEx("OFS_065", indx, obj_tag, Test_OFS_Callback, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "Test_OFS_ObjectCloseEx Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }*/

        status = OK;
    }while(FALSE);

    if( status != OK )
    {
        printf("Naveen status != OK   APIOfsObjectClose called %s, %s, %d\n",
                __FILE__, __FUNCTION__, __LINE__);

        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_070_AutoRedirectionStreamingForHTTPScheme", indx, status, OK);

    return (status);
}

/******************************************************************************
*
*  Function Name   : OFS_071_OFS_CachingForHTTPScheme
*
*  Description     : Test to check object creation in RDONLY modes
*                    for HTTP scheme
*                    [steps]:
*                    1. Create object  in  Read & Write mode using
*                       Test_OFS_ObjectOpen()
*                    2. Close the object using Test_OFS_ObjectClose()
*                    3. Delete the object using  Test_OFS_ObjectRemove()
*
*
*  Parameters      : [IN] USHORT indx ==> index to object shemes & modes
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/
STATUS OFS_071_OFS_CachingForHTTPScheme(USHORT indx)
{
    STATUS      status      = OK;
    OBJ_TAG     obj_tag     = 0;
    OFS_OBJ_PROPERTY obj_property;
    UBYTE content_len_str[HTTP_CONTENT_LENGTH_STRING_LEN] = {0,};
    UBYTE content_len_hdr[] = "content-length";
    ULONG content_str_len = HTTP_CONTENT_LENGTH_STRING_LEN;
    ULONG content_len = 0;
    UBYTE count = 0;

    /* OFS entry */
    Test_OFS_Entry("OFS_071_OFS_CachingForHTTPScheme", indx);

    do
    {
        for (count = 0; count < 2; count++)
        {
                /* create object tag */
                if(Test_OFS_APIOfsCreateObjectTag("OFS_065", indx,  &obj_tag,
                                        Test_OFS_Callback, OK) == NOT_OK)
                {
                        status = NOT_OK;
                        break;
                }

          Test_OFS_SetUpdatedStatus(&obj_tag, NOT_OK, 0);
                memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
                obj_property.type = OFS_OBJECT_EXTRA_INFO;
                obj_property.property.obj_extra_info.client_provides_memory = FALSE;

                if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                                        &obj_property, OK) == NOT_OK)
                {
                  DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                          "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                            obj_tag));
                  status = NOT_OK;
                        break;
                }

                memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
                obj_property.type = OFS_OBJECT_TIMEOUT;
                obj_property.property.obj_timeout.timeout = 500;
                if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                                        &obj_property, OK) == NOT_OK)
                {
                        status = NOT_OK;
                        break;
                }

                memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
                obj_property.type = OFS_HTTP_RESPONSE_HEADER_REQUIRED;
                if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                                        &obj_property, OK) == NOT_OK)
                {
                        status = NOT_OK;
                        break;
                }

                memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
                obj_property.type = OFS_CLOSE_NOTIFICATION_REQUIRED;
                if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                                        &obj_property, OK) == NOT_OK)
                {
                        status = NOT_OK;
                        break;
                }

                memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
                obj_property.type = OFS_SOCKET_PARAMS;
                obj_property.property.ofs_http_socket_params.is_streaming_data = FALSE;
                if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                                        &obj_property, OK) == NOT_OK)
                {
                        status = NOT_OK;
                        break;
                }


                /* open object */
                if(Test_OFS_ObjectOpenEx("OFS_065", indx, TEST_OFS_OBJECT_SIZE_1KB,
                                        &obj_tag, Test_OFS_Callback, OK) == NOT_OK)
                {
                    printf("Naveen Test_OFS_ObjectOpenEx failed %s, %s, %d\n",
                        __FILE__, __FUNCTION__, __LINE__);

                        status = NOT_OK;
                        break;
                }

                obj_property.type = OFS_HTTP_HEADER_ENTRY;
                obj_property.property.one_header_entry.entry = content_len_hdr;
                obj_property.property.one_header_entry.entry_length = strlen((char *)content_len_hdr);
                obj_property.property.one_header_entry.value_length = &content_str_len;
                obj_property.property.one_header_entry.value = content_len_str;


                if(Test_OFS_APIOfsGetObjectProperty("OFS_065", indx,  &obj_tag,
                                        &obj_property, OK) == NOT_OK)
                {
                        status = NOT_OK;
                        break;
                }

                content_len = atoi((const char *)content_len_str);

                if(Test_OFS_ReadObjectHTTPScheme("OFS_065", indx, content_len,
                                        &obj_tag, OK) == NOT_OK)
                {
                        status = NOT_OK;
                        break;
                }

                /* close object
                if(Test_OFS_ObjectCloseEx("OFS_065", indx, obj_tag, Test_OFS_Callback, OK) == NOT_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                            "Test_OFS_ObjectCloseEx Failed [obj_tag] = [%u]",
                            obj_tag));
                    status = NOT_OK;
                        break;
                }*/
        }

        status = OK;
    }while(FALSE);

    if( status != OK )
    {
        printf("Naveen status != OK   APIOfsObjectClose called %s, %s, %d\n",
                __FILE__, __FUNCTION__, __LINE__);

        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_071_OFS_CachingForHTTPScheme", indx, status, OK);

    return (status);
}

/******************************************************************************
*
*  Function Name   : OFS_072_OFS_CachingNegativeForHTTPScheme
*
*  Description     : Test to check object creation in RDONLY modes
*                    for HTTP scheme
*                    [steps]:
*                    1. Create object  in  Read & Write mode using
*                       Test_OFS_ObjectOpen()
*                    2. Close the object using Test_OFS_ObjectClose()
*                    3. Delete the object using  Test_OFS_ObjectRemove()
*
*
*  Parameters      : [IN] USHORT indx ==> index to object shemes & modes
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/
STATUS OFS_072_OFS_CachingNegativeForHTTPScheme(USHORT indx)
{
    STATUS      status      = OK;
    OBJ_TAG     obj_tag     = 0;
    OFS_OBJ_PROPERTY obj_property;
    UBYTE content_len_str[HTTP_CONTENT_LENGTH_STRING_LEN] = {0,};
    UBYTE content_len_hdr[] = "content-length";
    ULONG content_str_len = HTTP_CONTENT_LENGTH_STRING_LEN;
    ULONG content_len = 0;
    UBYTE count;

    /* OFS entry */
    Test_OFS_Entry("OFS_072_OFS_CachingNegativeForHTTPScheme", indx);

    do
    {
        for(count = 0; count < 2; count++)
        {
                /* create object tag */
                if(Test_OFS_APIOfsCreateObjectTag("OFS_065", indx,  &obj_tag,
                                        Test_OFS_Callback, OK) == NOT_OK)
                {
                        status = NOT_OK;
                        break;
                }

          Test_OFS_SetUpdatedStatus(&obj_tag, NOT_OK, 0);
                memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
                obj_property.type = OFS_OBJECT_EXTRA_INFO;
                obj_property.property.obj_extra_info.client_provides_memory = FALSE;

                if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                                        &obj_property, OK) == NOT_OK)
                {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
                        break;
                }

                memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
                obj_property.type = OFS_OBJECT_TIMEOUT;
                obj_property.property.obj_timeout.timeout = 500;
                if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                                        &obj_property, OK) == NOT_OK)
                {
                        status = NOT_OK;
                        break;
                }

                memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
                obj_property.type = OFS_HTTP_RESPONSE_HEADER_REQUIRED;
                if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                                        &obj_property, OK) == NOT_OK)
                {
                        status = NOT_OK;
                        break;
                }

                memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
                obj_property.type = OFS_CLOSE_NOTIFICATION_REQUIRED;
                if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                                        &obj_property, OK) == NOT_OK)
                {
                        status = NOT_OK;
                        break;
                }

                memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
                obj_property.type = OFS_SOCKET_PARAMS;
                obj_property.property.ofs_http_socket_params.is_streaming_data = FALSE;
                if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                                        &obj_property, OK) == NOT_OK)
                {
                        status = NOT_OK;
                        break;
                }


                /* open object */
                if(Test_OFS_ObjectOpenEx("OFS_065", indx, TEST_OFS_OBJECT_SIZE_1KB,
                                        &obj_tag, Test_OFS_Callback, OK) == NOT_OK)
                {
                    printf("Naveen Test_OFS_ObjectOpenEx failed %s, %s, %d\n",
                        __FILE__, __FUNCTION__, __LINE__);

                        status = NOT_OK;
                        break;
                }

                obj_property.type = OFS_HTTP_HEADER_ENTRY;
                obj_property.property.one_header_entry.entry = content_len_hdr;
                obj_property.property.one_header_entry.entry_length = strlen((char *)content_len_hdr);
                obj_property.property.one_header_entry.value_length = &content_str_len;
                obj_property.property.one_header_entry.value = content_len_str;


                if(Test_OFS_APIOfsGetObjectProperty("OFS_065", indx,  &obj_tag,
                                        &obj_property, OK) == NOT_OK)
                {
                        status = NOT_OK;
                        break;
                }

                content_len = atoi((const char *)content_len_str);

                if(Test_OFS_ReadObjectHTTPScheme("OFS_065", indx, content_len,
                                        &obj_tag, OK) == NOT_OK)
                {
                status = NOT_OK;
                        break;
                }

                /* close object
                if(Test_OFS_ObjectCloseEx("OFS_065", indx, obj_tag, Test_OFS_Callback, OK) == NOT_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                            "Test_OFS_ObjectCloseEx Failed [obj_tag] = [%u]",
                            obj_tag));
                    status = NOT_OK;
                        break;
                }*/
                sleep(10);
        }

        status = OK;
    }while(FALSE);

    if( status != OK )
    {
        printf("Naveen status != OK   APIOfsObjectClose called %s, %s, %d\n",
                __FILE__, __FUNCTION__, __LINE__);

        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_073_OFS_CachingNegativeForHTTPScheme", indx, status, OK);

    return (status);
}

/******************************************************************************
*
*  Function Name   : OFS_073_PersistanceConnStreamingForHTTPScheme
*
*  Description     : Test to check object creation in RDONLY modes
*                    for HTTP scheme
*                    [steps]:
*                    1. Create object  in  Read & Write mode using
*                       Test_OFS_ObjectOpen()
*                    2. Close the object using Test_OFS_ObjectClose()
*                    3. Delete the object using  Test_OFS_ObjectRemove()
*
*
*  Parameters      : [IN] USHORT indx ==> index to object shemes & modes
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/
STATUS OFS_073_OFS_PersistanceConnStreamingForHTTPScheme(USHORT indx)
{
    STATUS      status      = OK;
    OBJ_TAG     obj_tag     = 0;
    OFS_OBJ_PROPERTY obj_property;
    UBYTE content_len_str[HTTP_CONTENT_LENGTH_STRING_LEN] = {0,};
    UBYTE content_len_hdr[] = "content-length";
    ULONG content_str_len = HTTP_CONTENT_LENGTH_STRING_LEN;
    ULONG content_len = 0;
    UBYTE count;
    UBYTE *Url = "http://10.100.88.171/NDS_Teamouting/20120608_113637.jpg";

    /* OFS entry */
    Test_OFS_Entry("OFS_073_PersistanceConnStreamingForHTTPScheme", indx);

    do
    {
        for(count = 0; count < 2; count++)
        {
                if(1 == count)
                {
                   g_test_ofs_tc_input_params[count].object_name =  Url;
                }
                /* create object tag */
                if(Test_OFS_APIOfsCreateObjectTag("OFS_065", indx,  &obj_tag,
                                        Test_OFS_Callback, OK) == NOT_OK)
                {
                status = NOT_OK;
                        break;
                }

          Test_OFS_SetUpdatedStatus(&obj_tag, NOT_OK, 0);
                memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
                obj_property.type = OFS_OBJECT_EXTRA_INFO;
                obj_property.property.obj_extra_info.client_provides_memory = FALSE;

                if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                                        &obj_property, OK) == NOT_OK)
                {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
                        break;
                }

                memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
                obj_property.type = OFS_OBJECT_TIMEOUT;
                obj_property.property.obj_timeout.timeout = 500;
                if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                                        &obj_property, OK) == NOT_OK)
                {
                status = NOT_OK;
                        break;
                }

                memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
                obj_property.type = OFS_HTTP_RESPONSE_HEADER_REQUIRED;
                if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                                        &obj_property, OK) == NOT_OK)
                {
                status = NOT_OK;
                        break;
                }

                memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
                obj_property.type = OFS_CLOSE_NOTIFICATION_REQUIRED;
                if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                                        &obj_property, OK) == NOT_OK)
                {
                status = NOT_OK;
                        break;
                }

                memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
                obj_property.type = OFS_SOCKET_PARAMS;
                obj_property.property.ofs_http_socket_params.is_streaming_data = FALSE;
                if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                                        &obj_property, OK) == NOT_OK)
                {
                status = NOT_OK;
                        break;
                }


                /* open object */
                if(Test_OFS_ObjectOpenEx("OFS_065", indx, TEST_OFS_OBJECT_SIZE_1KB,
                                        &obj_tag, Test_OFS_Callback, OK) == NOT_OK)
                {
                    printf("Naveen Test_OFS_ObjectOpenEx failed %s, %s, %d\n",
                        __FILE__, __FUNCTION__, __LINE__);

                    status = NOT_OK;
                    break;
                }

                obj_property.type = OFS_HTTP_HEADER_ENTRY;
                obj_property.property.one_header_entry.entry = content_len_hdr;
                obj_property.property.one_header_entry.entry_length = strlen((char *)content_len_hdr);
                obj_property.property.one_header_entry.value_length = &content_str_len;
                obj_property.property.one_header_entry.value = content_len_str;


                if(Test_OFS_APIOfsGetObjectProperty("OFS_065", indx,  &obj_tag,
                                        &obj_property, OK) == NOT_OK)
                {
                status = NOT_OK;
                        break;
                }

                content_len = atoi((const char *)content_len_str);

                if(Test_OFS_ReadObjectHTTPScheme("OFS_065", indx, content_len,
                                        &obj_tag, OK) == NOT_OK)
                {
                status = NOT_OK;
                        break;
                }

                /* close object
                if(Test_OFS_ObjectCloseEx("OFS_065", indx, obj_tag, Test_OFS_Callback, OK) == NOT_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                            "Test_OFS_ObjectCloseEx Failed [obj_tag] = [%u]",
                            obj_tag));
                    status = NOT_OK;
                        break;
                }*/
        }

        status = OK;
    }while(FALSE);

    if( status != OK )
    {
        printf("Naveen status != OK   APIOfsObjectClose called %s, %s, %d\n",
                __FILE__, __FUNCTION__, __LINE__);

        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_073_PersistanceConnStreamingForHTTPScheme", indx, status, OK);

    return (status);
}

/******************************************************************************
*
*  Function Name   : OFS_074_PersistanceConnPosterForHTTPScheme
*
*  Description     : Test to check object creation in RDONLY modes
*                    for HTTP scheme
*                    [steps]:
*                    1. Create object  in  Read & Write mode using
*                       Test_OFS_ObjectOpen()
*                    2. Close the object using Test_OFS_ObjectClose()
*                    3. Delete the object using  Test_OFS_ObjectRemove()
*
*
*  Parameters      : [IN] USHORT indx ==> index to object shemes & modes
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/
STATUS OFS_074_PersistanceConnPosterForHTTPScheme(USHORT indx)
{
    STATUS      status      = OK;
    OBJ_TAG     obj_tag     = 0;
    OFS_OBJ_PROPERTY obj_property;
    UBYTE content_len_str[HTTP_CONTENT_LENGTH_STRING_LEN] = {0,};
    UBYTE content_len_hdr[] = "content-length";
    ULONG content_str_len = HTTP_CONTENT_LENGTH_STRING_LEN;
    ULONG content_len = 0;
    UBYTE count;
    UBYTE *Url = "http://10.100.88.171/NDS_Teamouting/20120608_113637.jpg";

    /* OFS entry */
    Test_OFS_Entry("OFS_074_PersistanceConnPosterForHTTPScheme", indx);

    do
    {
        for(count = 0; count < 2; count++)
        {
                if(1 == count)
                {
                        g_test_ofs_tc_input_params[count].object_name =  Url;
                }
                /* create object tag */
                if(Test_OFS_APIOfsCreateObjectTag("OFS_065", indx,  &obj_tag,
                                        Test_OFS_Callback, OK) == NOT_OK)
                {
                status = NOT_OK;
                        break;
                }

          Test_OFS_SetUpdatedStatus(&obj_tag, NOT_OK, 0);
                memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
                obj_property.type = OFS_OBJECT_EXTRA_INFO;
                obj_property.property.obj_extra_info.client_provides_memory = FALSE;

                if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                                        &obj_property, OK) == NOT_OK)
                {
                         DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                                "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                                obj_tag));
                      status = NOT_OK;
                        break;
                }

                memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
                obj_property.type = OFS_OBJECT_TIMEOUT;
                obj_property.property.obj_timeout.timeout = 500;
                if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                                        &obj_property, OK) == NOT_OK)
                {
                status = NOT_OK;
                        break;
                }

                memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
                obj_property.type = OFS_HTTP_RESPONSE_HEADER_REQUIRED;
                if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                                        &obj_property, OK) == NOT_OK)
                {
                status = NOT_OK;
                        break;
                }

                memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
                obj_property.type = OFS_CLOSE_NOTIFICATION_REQUIRED;
                if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                                        &obj_property, OK) == NOT_OK)
                {
                status = NOT_OK;
                        break;
                }

                memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
                obj_property.type = OFS_SOCKET_PARAMS;
                obj_property.property.ofs_http_socket_params.is_streaming_data = FALSE;
                if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                                        &obj_property, OK) == NOT_OK)
                {
                status = NOT_OK;
                        break;
                }


                /* open object */
                if(Test_OFS_ObjectOpenEx("OFS_065", indx, TEST_OFS_OBJECT_SIZE_1KB,
                                        &obj_tag, Test_OFS_Callback, OK) == NOT_OK)
                {
                    printf("Naveen Test_OFS_ObjectOpenEx failed %s, %s, %d\n",
                        __FILE__, __FUNCTION__, __LINE__);

                    status = NOT_OK;
                    break;
                }

                obj_property.type = OFS_HTTP_HEADER_ENTRY;
                obj_property.property.one_header_entry.entry = content_len_hdr;
                obj_property.property.one_header_entry.entry_length = strlen((char *)content_len_hdr);
                obj_property.property.one_header_entry.value_length = &content_str_len;
                obj_property.property.one_header_entry.value = content_len_str;


                if(Test_OFS_APIOfsGetObjectProperty("OFS_065", indx,  &obj_tag,
                                        &obj_property, OK) == NOT_OK)
                {
                status = NOT_OK;
                        break;
                }

                content_len = atoi((const char *)content_len_str);

                if(Test_OFS_ReadObjectHTTPScheme("OFS_065", indx, content_len,
                                        &obj_tag, OK) == NOT_OK)
                {
                status = NOT_OK;
                        break;
                }

                /* close object
                if(Test_OFS_ObjectCloseEx("OFS_065", indx, obj_tag, Test_OFS_Callback, OK) == NOT_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                            "Test_OFS_ObjectCloseEx Failed [obj_tag] = [%u]",
                            obj_tag));
                    status = NOT_OK;
                        break;
                }*/
        }
        status = OK;
    }while(FALSE);

    if( status != OK )
    {
        printf("Naveen status != OK   APIOfsObjectClose called %s, %s, %d\n",
                __FILE__, __FUNCTION__, __LINE__);

        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_074_PersistanceConnPosterForHTTPScheme", indx, status, OK);

    return (status);
}

/******************************************************************************
*
*  Function Name   : OFS_075_DownLoadPriorityForHTTPScheme
*
*  Description     : Test to check object creation in RDONLY modes
*                    for HTTP scheme
*                    [steps]:
*                    1. Create object  in  Read & Write mode using
*                       Test_OFS_ObjectOpen()
*                    2. Close the object using Test_OFS_ObjectClose()
*                    3. Delete the object using  Test_OFS_ObjectRemove()
*
*
*  Parameters      : [IN] USHORT indx ==> index to object shemes & modes
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/
STATUS OFS_075_DownLoadPriorityForHTTPScheme(USHORT indx)
{
    STATUS      status      = OK;
    OBJ_TAG     obj_tag[2]     = {0,};
    OFS_OBJ_PROPERTY obj_property;
    UBYTE content_len_str[HTTP_CONTENT_LENGTH_STRING_LEN] = {0,};
    UBYTE content_len_hdr[] = "content-length";
    ULONG content_str_len = HTTP_CONTENT_LENGTH_STRING_LEN;
    ULONG obj_tag_tmp;
    ULONG content_len = 0;
    UBYTE *buffer = (UBYTE *) malloc (5000000 * sizeof(UBYTE));
    UBYTE count = 0;
    ULONG event = 0;
    UBYTE Url = "http://10.100.88.171/NDS_Teamouting/20120608_113637.jpg";

    /* OFS entry */
    Test_OFS_Entry("OFS_075_DownLoadPriorityForHTTPScheme", indx);

    do
    {
        for (count = 0; count < 2; count++)
        {
                /* create object tag */
                if(Test_OFS_APIOfsCreateObjectTag("OFS_075", indx,  &obj_tag[count],
                                        Test_OFS_Callback, OK) == NOT_OK)
                {
                status = NOT_OK;
                        break;
                }

                Test_OFS_SetUpdatedStatus(&obj_tag, NOT_OK, 0);
                memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
                obj_property.type = OFS_OBJECT_EXTRA_INFO;
                obj_property.property.obj_extra_info.client_provides_memory = FALSE;

                if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag[count],
                                        &obj_property, OK) == NOT_OK)
                {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                obj_tag));
                status = NOT_OK;
                        break;
                }

                memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
                obj_property.type = OFS_OBJECT_TIMEOUT;
                obj_property.property.obj_timeout.timeout = 500;
                if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag[count],
                                        &obj_property, OK) == NOT_OK)
                {
                status = NOT_OK;
                        break;
                }

                memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
                obj_property.type = OFS_HTTP_RESPONSE_HEADER_REQUIRED;
                if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag[count],
                                        &obj_property, OK) == NOT_OK)
                {
                status = NOT_OK;
                        break;
                }

                memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
                obj_property.type = OFS_CLOSE_NOTIFICATION_REQUIRED;
                if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag[count],
                                        &obj_property, OK) == NOT_OK)
                {
                status = NOT_OK;
                        break;
                }

                memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
                obj_property.type = OFS_SOCKET_PARAMS;
                obj_property.property.ofs_http_socket_params.is_streaming_data = FALSE;
                if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag[count],
                                        &obj_property, OK) == NOT_OK)
                {
                status = NOT_OK;
                        break;
                }

                memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
                obj_property.type = OFS_OBJECT_DOWNLOAD_PRIORITY;
                if( count == 0)
                {
                        obj_property.property.obj_download_priority.download_priority = OFS_OBJ_DOWNLOAD_PRIORITY_LOW;
                }
                else
                {
                        obj_property.property.obj_download_priority.download_priority = OFS_OBJ_DOWNLOAD_PRIORITY_HIGH;
                }
                if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag[count],
                                        &obj_property, OK) == NOT_OK)
                {
                status = NOT_OK;
                        break;
                }
                if(APIOfsObjectOpenEx (Url, "r", 100000, obj_tag[count], Test_OFS_Callback) == NOT_OK)
                {
                    status = NOT_OK;
                       DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, " ",
                          "  <<<<< APIOfsObjectOpen - FAILED >>>>> expected_error_status = [%u], [ofs_status] = [%u] ,[obj_tag]= [%u]",
                          OK, status, obj_tag[count]));
                        break;
                }

                status = OK;
        }

        if(status == NOT_OK)
        {
            break;
        }

        count = 0;
        while (TRUE)
        {
            CoreDroidSemPend(TEST_OFS_SEM_OS_TIME_OUT_25_SEC);
            Test_OFS_GetUpdatedStatus(&obj_tag_tmp, "OFS_075", &status, &event);
            if(EV_OFS_OBJ_HEADER_ACQUIRED == event)
            {
                continue;
            }
            if (EV_OFS_OBJ_RESPONSE_RECEIVED == event)
            {
                status = APIOfsReadObject(obj_tag_tmp, buffer, 5000000);
                if (NOT_OK == status)
                {
                   break;
                }
            }
            else if(EV_OFS_OBJECT_ACQUIRED == event)
            {
                if (count < 2)
                {
                    count++;
                }
                else
                {
                    status = OK;
                    break;
                }
            }
        }

        if (NOT_OK == status)
        {
           break;
        }

        /* close object
        if(Test_OFS_ObjectCloseEx("OFS_065", indx, obj_tag, Test_OFS_Callback, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "Test_OFS_ObjectCloseEx Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }*/

        status = OK;
    }while(FALSE);

    if( status != OK )
    {
        printf("Naveen status != OK   APIOfsObjectClose called %s, %s, %d\n",
                __FILE__, __FUNCTION__, __LINE__);

        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_075_DownLoadPriorityForHTTPScheme", indx, status, OK);

    return (status);
}

/******************************************************************************
*
*  Function Name   : OFS_076_NetworkErrorForHTTPScheme
*
*  Description     : Test to check object creation in RDONLY modes
*                    for HTTP scheme
*                    [steps]:
*                    1. Create object  in  Read & Write mode using
*                       Test_OFS_ObjectOpen()
*                    2. Close the object using Test_OFS_ObjectClose()
*                    3. Delete the object using  Test_OFS_ObjectRemove()
*
*
*  Parameters      : [IN] USHORT indx ==> index to object shemes & modes
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/
STATUS OFS_076_NetworkErrorForHTTPScheme(USHORT indx)
{
    STATUS      status      = OK;
    OBJ_TAG     obj_tag     = 0;
    OFS_OBJ_PROPERTY obj_property;
    UBYTE content_len_str[HTTP_CONTENT_LENGTH_STRING_LEN] = {0,};
    UBYTE content_len_hdr[] = "content-length";
    ULONG content_str_len = HTTP_CONTENT_LENGTH_STRING_LEN;
    ULONG content_len = 0;

    /* OFS entry */
    Test_OFS_Entry("OFS_076_NetworkErrorForHTTPScheme", indx);

    do
    {
        /* create object tag */
        if(Test_OFS_APIOfsCreateObjectTag("OFS_076", indx,  &obj_tag,
                Test_OFS_Callback, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_EXTRA_INFO;
        obj_property.property.obj_extra_info.client_provides_memory = FALSE;

        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        Test_OFS_SetUpdatedStatus(&obj_tag, NOT_OK, 0);
        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_TIMEOUT;
        obj_property.property.obj_timeout.timeout = 500;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_HTTP_RESPONSE_HEADER_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_CLOSE_NOTIFICATION_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_SOCKET_PARAMS;
        obj_property.property.ofs_http_socket_params.is_streaming_data = FALSE;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }


        /* open object */
        if(Test_OFS_ObjectOpenEx("OFS_065", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, Test_OFS_Callback, OK) == NOT_OK)
        {
            printf("Naveen Test_OFS_ObjectOpenEx failed %s, %s, %d\n",
                        __FILE__, __FUNCTION__, __LINE__);

            status = NOT_OK;
            break;
        }

        obj_property.type = OFS_HTTP_HEADER_ENTRY;
        obj_property.property.one_header_entry.entry = content_len_hdr;
        obj_property.property.one_header_entry.entry_length = strlen((char *)content_len_hdr);
        obj_property.property.one_header_entry.value_length = &content_str_len;
        obj_property.property.one_header_entry.value = content_len_str;


        if(Test_OFS_APIOfsGetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        content_len = atoi((const char *)content_len_str);

        if(Test_OFS_ReadObjectHTTPScheme("OFS_065", indx, content_len,
                       &obj_tag, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        /* close object
        if(Test_OFS_ObjectCloseEx("OFS_065", indx, obj_tag, Test_OFS_Callback, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "Test_OFS_ObjectCloseEx Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }*/

        status = OK;
    }while(FALSE);

    if( status != OK )
    {
        printf("Naveen status != OK   APIOfsObjectClose called %s, %s, %d\n",
                __FILE__, __FUNCTION__, __LINE__);

        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_076_NetworkErrorForHTTPScheme", indx, status, NOT_OK);

    return (status);
}

/******************************************************************************
*
*  Function Name   : OFS_077_HTTP404ErrorForHTTPScheme
*
*  Description     : Test to check object creation in RDONLY modes
*                    for HTTP scheme
*                    [steps]:
*                    1. Create object  in  Read & Write mode using
*                       Test_OFS_ObjectOpen()
*                    2. Close the object using Test_OFS_ObjectClose()
*                    3. Delete the object using  Test_OFS_ObjectRemove()
*
*
*  Parameters      : [IN] USHORT indx ==> index to object shemes & modes
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/
STATUS OFS_077_HTTP404ErrorForHTTPScheme(USHORT indx)
{
    STATUS      status      = OK;
    OBJ_TAG     obj_tag     = 0;
    OFS_OBJ_PROPERTY obj_property;

    /* OFS entry */
    Test_OFS_Entry("OFS_077_HTTP404ErrorForHTTPScheme", indx);

    do
    {
        /* create object tag */
        if(Test_OFS_APIOfsCreateObjectTag("OFS_065", indx,  &obj_tag,
                Test_OFS_Callback, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

     Test_OFS_SetUpdatedStatus(&obj_tag, NOT_OK, 0);
        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_EXTRA_INFO;
        obj_property.property.obj_extra_info.client_provides_memory = FALSE;

        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_TIMEOUT;
        obj_property.property.obj_timeout.timeout = 500;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_HTTP_RESPONSE_HEADER_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_CLOSE_NOTIFICATION_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_SOCKET_PARAMS;
        obj_property.property.ofs_http_socket_params.is_streaming_data = FALSE;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }


        /* open object */
        if(Test_OFS_ObjectOpenEx("OFS_065", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, Test_OFS_Callback, OK) == NOT_OK)
        {
            printf("Naveen Test_OFS_ObjectOpenEx failed %s, %s, %d\n",
                        __FILE__, __FUNCTION__, __LINE__);

            status = NOT_OK;
            break;
        }

        /* close object
        if(Test_OFS_ObjectCloseEx("OFS_065", indx, obj_tag, Test_OFS_Callback, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "Test_OFS_ObjectCloseEx Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }*/

        status = OK;
    }while(FALSE);

    if( status != OK )
    {
        printf("Naveen status != OK   APIOfsObjectClose called %s, %s, %d\n",
                __FILE__, __FUNCTION__, __LINE__);

        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_077_HTTP404ErrorForHTTPScheme", indx, status, NOT_OK);
    if(OK!=status)
    return (OK);
}

/******************************************************************************
*
*  Function Name   : OFS_078_HTTPErrorRespRequiredForHTTPScheme
*
*  Description     : Test to check object creation in RDONLY modes
*                    for HTTP scheme
*                    [steps]:
*                    1. Create object  in  Read & Write mode using
*                       Test_OFS_ObjectOpen()
*                    2. Close the object using Test_OFS_ObjectClose()
*                    3. Delete the object using  Test_OFS_ObjectRemove()
*
*
*  Parameters      : [IN] USHORT indx ==> index to object shemes & modes
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/
STATUS OFS_078_HTTPErrorRespRequiredForHTTPScheme(USHORT indx)
{
    STATUS      status      = OK;
    OBJ_TAG     obj_tag     = 0;
    OFS_OBJ_PROPERTY obj_property;
    UBYTE content_len_str[HTTP_CONTENT_LENGTH_STRING_LEN] = {0,};
    UBYTE content_len_hdr[] = "content-length";
    ULONG content_str_len = HTTP_CONTENT_LENGTH_STRING_LEN;
    ULONG content_len = 0;

    /* OFS entry */
    Test_OFS_Entry("OFS_078_HTTPErrorRespRequiredForHTTPScheme", indx);

    do
    {
        /* create object tag */
        if(Test_OFS_APIOfsCreateObjectTag("OFS_065", indx,  &obj_tag,
                Test_OFS_Callback, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

     Test_OFS_SetUpdatedStatus(&obj_tag, NOT_OK, 0);
        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_EXTRA_INFO;
        obj_property.property.obj_extra_info.client_provides_memory = FALSE;

        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_TIMEOUT;
        obj_property.property.obj_timeout.timeout = 500;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_HTTP_RESPONSE_HEADER_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_CLOSE_NOTIFICATION_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_SOCKET_PARAMS;
        obj_property.property.ofs_http_socket_params.is_streaming_data = FALSE;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_HTTP_ERROR_RESPONSE_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }


        /* open object */
        if(Test_OFS_ObjectOpenEx("OFS_065", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, Test_OFS_Callback, OK) == NOT_OK)
        {
            printf("Naveen Test_OFS_ObjectOpenEx failed %s, %s, %d\n",
                        __FILE__, __FUNCTION__, __LINE__);

            status = NOT_OK;
            break;
        }

        obj_property.type = OFS_HTTP_HEADER_ENTRY;
        obj_property.property.one_header_entry.entry = content_len_hdr;
        obj_property.property.one_header_entry.entry_length = strlen((char *)content_len_hdr);
        obj_property.property.one_header_entry.value_length = &content_str_len;
        obj_property.property.one_header_entry.value = content_len_str;


        if(Test_OFS_APIOfsGetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        content_len = atoi((const char *)content_len_str);

        if(Test_OFS_ReadObjectHTTPScheme("OFS_065", indx, content_len,
                       &obj_tag, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        /* close object
        if(Test_OFS_ObjectCloseEx("OFS_065", indx, obj_tag, Test_OFS_Callback, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "Test_OFS_ObjectCloseEx Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }*/

        status = OK;
    }while(FALSE);

    if( status != OK )
    {
        printf("Naveen status != OK   APIOfsObjectClose called %s, %s, %d\n",
                __FILE__, __FUNCTION__, __LINE__);

        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_078_HTTPErrorRespRequiredForHTTPScheme", indx, status, OK);

    return (status);
}

/******************************************************************************
*
*  Function Name   : OFS_079_HTTPChunkResponsePosterForHTTPScheme
*
*  Description     : Test to check object creation in RDONLY modes
*                    for HTTP scheme
*                    [steps]:
*                    1. Create object  in  Read & Write mode using
*                       Test_OFS_ObjectOpen()
*                    2. Close the object using Test_OFS_ObjectClose()
*                    3. Delete the object using  Test_OFS_ObjectRemove()
*
*
*  Parameters      : [IN] USHORT indx ==> index to object shemes & modes
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/
STATUS OFS_079_HTTPChunkResponsePosterForHTTPScheme(USHORT indx)
{
    STATUS      status      = OK;
    OBJ_TAG     obj_tag     = 0;
    OFS_OBJ_PROPERTY obj_property;
    UBYTE content_len_str[HTTP_CONTENT_LENGTH_STRING_LEN] = {0,};
    UBYTE content_len_hdr[] = "content-length";
    ULONG content_str_len = HTTP_CONTENT_LENGTH_STRING_LEN;
    ULONG content_len = 0;

    /* OFS entry */
    Test_OFS_Entry("OFS_079_HTTPChunkResponsePosterForHTTPScheme", indx);

    do
    {
        /* create object tag */
        if(Test_OFS_APIOfsCreateObjectTag("OFS_065", indx,  &obj_tag,
                Test_OFS_Callback, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

     Test_OFS_SetUpdatedStatus(&obj_tag, NOT_OK, 0);
        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_EXTRA_INFO;
        obj_property.property.obj_extra_info.client_provides_memory = FALSE;

        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_TIMEOUT;
        obj_property.property.obj_timeout.timeout = 500;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_HTTP_RESPONSE_HEADER_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_CLOSE_NOTIFICATION_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_SOCKET_PARAMS;
        obj_property.property.ofs_http_socket_params.is_streaming_data = FALSE;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }


        /* open object */
        if(Test_OFS_ObjectOpenEx("OFS_065", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, Test_OFS_Callback, OK) == NOT_OK)
        {
            printf("Naveen Test_OFS_ObjectOpenEx failed %s, %s, %d\n",
                        __FILE__, __FUNCTION__, __LINE__);

            status = NOT_OK;
            break;
        }

        obj_property.type = OFS_HTTP_HEADER_ENTRY;
        obj_property.property.one_header_entry.entry = content_len_hdr;
        obj_property.property.one_header_entry.entry_length = strlen((char *)content_len_hdr);
        obj_property.property.one_header_entry.value_length = &content_str_len;
        obj_property.property.one_header_entry.value = content_len_str;


        if(Test_OFS_APIOfsGetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        content_len = atoi((const char *)content_len_str);

        if(Test_OFS_ReadObjectHTTPScheme("OFS_065", indx, content_len,
                       &obj_tag, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        /* close object
        if(Test_OFS_ObjectCloseEx("OFS_065", indx, obj_tag, Test_OFS_Callback, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "Test_OFS_ObjectCloseEx Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }*/

        status = OK;
    }while(FALSE);

    if( status != OK )
    {
        printf("Naveen status != OK   APIOfsObjectClose called %s, %s, %d\n",
                __FILE__, __FUNCTION__, __LINE__);

        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_079_HTTPChunkResponsePosterForHTTPScheme", indx, status, OK);

    return (status);
}

/******************************************************************************
*
*  Function Name   : OFS_080_HTTPChunkResponseStreamingForHTTPScheme
*
*  Description     : Test to check object creation in RDONLY modes
*                    for HTTP scheme
*                    [steps]:
*                    1. Create object  in  Read & Write mode using
*                       Test_OFS_ObjectOpen()
*                    2. Close the object using Test_OFS_ObjectClose()
*                    3. Delete the object using  Test_OFS_ObjectRemove()
*
*
*  Parameters      : [IN] USHORT indx ==> index to object shemes & modes
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/
STATUS OFS_080_HTTPChunkResponseStreamingForHTTPScheme(USHORT indx)
{
    STATUS      status      = OK;
    OBJ_TAG     obj_tag     = 0;
    OFS_OBJ_PROPERTY obj_property;
    UBYTE content_len_str[HTTP_CONTENT_LENGTH_STRING_LEN] = {0,};
    UBYTE content_len_hdr[] = "content-length";
    ULONG content_str_len = HTTP_CONTENT_LENGTH_STRING_LEN;
    ULONG content_len = 0;

    /* OFS entry */
    Test_OFS_Entry("OFS_080_HTTPChunkResponseStreamingForHTTPScheme", indx);

    do
    {
        /* create object tag */
        if(Test_OFS_APIOfsCreateObjectTag("OFS_065", indx,  &obj_tag,
                Test_OFS_Callback, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

     Test_OFS_SetUpdatedStatus(&obj_tag, NOT_OK, 0);
        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_EXTRA_INFO;
        obj_property.property.obj_extra_info.client_provides_memory = FALSE;

        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_TIMEOUT;
        obj_property.property.obj_timeout.timeout = 500;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_HTTP_RESPONSE_HEADER_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_CLOSE_NOTIFICATION_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_SOCKET_PARAMS;
        obj_property.property.ofs_http_socket_params.is_streaming_data = FALSE;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }


        /* open object */
        if(Test_OFS_ObjectOpenEx("OFS_065", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, Test_OFS_Callback, OK) == NOT_OK)
        {
            printf("Naveen Test_OFS_ObjectOpenEx failed %s, %s, %d\n",
                        __FILE__, __FUNCTION__, __LINE__);

            status = NOT_OK;
            break;
        }

        obj_property.type = OFS_HTTP_HEADER_ENTRY;
        obj_property.property.one_header_entry.entry = content_len_hdr;
        obj_property.property.one_header_entry.entry_length = strlen((char *)content_len_hdr);
        obj_property.property.one_header_entry.value_length = &content_str_len;
        obj_property.property.one_header_entry.value = content_len_str;


        if(Test_OFS_APIOfsGetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        content_len = atoi((const char *)content_len_str);

        if(Test_OFS_ReadObjectHTTPScheme("OFS_065", indx, content_len,
                       &obj_tag, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        /* close object
        if(Test_OFS_ObjectCloseEx("OFS_065", indx, obj_tag, Test_OFS_Callback, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "Test_OFS_ObjectCloseEx Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }*/

        status = OK;
    }while(FALSE);

    if( status != OK )
    {
        printf("Naveen status != OK   APIOfsObjectClose called %s, %s, %d\n",
                __FILE__, __FUNCTION__, __LINE__);

        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_080_HTTPChunkResponseStreamingForHTTPScheme", indx, status, OK);

    return (status);
}

/******************************************************************************
*
*  Function Name   : OFS_081_ObjectAcquisitionTimeOutForHTTPScheme
*
*  Description     : Test to check object creation in RDONLY modes
*                    for HTTP scheme
*                    [steps]:
*                    1. Create object  in  Read & Write mode using
*                       Test_OFS_ObjectOpen()
*                    2. Close the object using Test_OFS_ObjectClose()
*                    3. Delete the object using  Test_OFS_ObjectRemove()
*
*
*  Parameters      : [IN] USHORT indx ==> index to object shemes & modes
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/
STATUS OFS_081_ObjectAcquisitionTimeOutForHTTPScheme(USHORT indx)
{
    STATUS      status      = OK;
    OBJ_TAG     obj_tag     = 0;
    OFS_OBJ_PROPERTY obj_property;
    UBYTE content_len_str[HTTP_CONTENT_LENGTH_STRING_LEN] = {0,};
    UBYTE content_len_hdr[] = "content-length";
    ULONG content_str_len = HTTP_CONTENT_LENGTH_STRING_LEN;
    ULONG content_len = 0;

    /* OFS entry */
    Test_OFS_Entry("OFS_081_ObjectAcquisitionTimeOutForHTTPScheme", indx);

    do
    {
        /* create object tag */
        if(Test_OFS_APIOfsCreateObjectTag("OFS_065", indx,  &obj_tag,
                Test_OFS_Callback, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

     Test_OFS_SetUpdatedStatus(&obj_tag, NOT_OK, 0);
        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_EXTRA_INFO;
        obj_property.property.obj_extra_info.client_provides_memory = FALSE;

        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_TIMEOUT;
        obj_property.property.obj_timeout.timeout = 100;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_HTTP_RESPONSE_HEADER_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_CLOSE_NOTIFICATION_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_SOCKET_PARAMS;
        obj_property.property.ofs_http_socket_params.is_streaming_data = FALSE;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }


        /* open object */
        if(Test_OFS_ObjectOpenEx("OFS_065", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, Test_OFS_Callback, OK) == NOT_OK)
        {
            printf("Naveen Test_OFS_ObjectOpenEx failed %s, %s, %d\n",
                        __FILE__, __FUNCTION__, __LINE__);

            status = NOT_OK;
            break;
        }

        obj_property.type = OFS_HTTP_HEADER_ENTRY;
        obj_property.property.one_header_entry.entry = content_len_hdr;
        obj_property.property.one_header_entry.entry_length = strlen((char *)content_len_hdr);
        obj_property.property.one_header_entry.value_length = &content_str_len;
        obj_property.property.one_header_entry.value = content_len_str;


        if(Test_OFS_APIOfsGetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        content_len = atoi((const char *)content_len_str);

        if(Test_OFS_ReadObjectHTTPScheme("OFS_065", indx, content_len,
                       &obj_tag, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        /* close object
        if(Test_OFS_ObjectCloseEx("OFS_065", indx, obj_tag, Test_OFS_Callback, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "Test_OFS_ObjectCloseEx Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }*/

        status = OK;
    }while(FALSE);

    if( status != OK )
    {
        printf("Naveen status != OK   APIOfsObjectClose called %s, %s, %d\n",
                __FILE__, __FUNCTION__, __LINE__);

        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_081_ObjectAcquisitionTimeOutForHTTPScheme", indx, status, OK);

    return (status);
}

/******************************************************************************
*
*  Function Name   : OFS_082_HTTPAuthenticationForHTTPScheme
*
*  Description     : Test to check object creation in RDONLY modes
*                    for HTTP scheme
*                    [steps]:
*                    1. Create object  in  Read & Write mode using
*                       Test_OFS_ObjectOpen()
*                    2. Close the object using Test_OFS_ObjectClose()
*                    3. Delete the object using  Test_OFS_ObjectRemove()
*
*
*  Parameters      : [IN] USHORT indx ==> index to object shemes & modes
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
******************************************************************************/
STATUS OFS_082_HTTPAuthenticationForHTTPScheme(USHORT indx)
{
    STATUS      status      = OK;
    OBJ_TAG     obj_tag     = 0;
    OFS_OBJ_PROPERTY obj_property;
    UBYTE content_len_str[HTTP_CONTENT_LENGTH_STRING_LEN] = {0,};
    UBYTE content_len_hdr[] = "content-length";
    ULONG content_str_len = HTTP_CONTENT_LENGTH_STRING_LEN;
    ULONG content_len = 0;

    /* OFS entry */
    Test_OFS_Entry("OFS_082_HTTPAuthenticationForHTTPScheme", indx);

    do
    {
        /* create object tag */
        if(Test_OFS_APIOfsCreateObjectTag("OFS_065", indx,  &obj_tag,
                Test_OFS_Callback, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

     Test_OFS_SetUpdatedStatus(&obj_tag, NOT_OK, 0);
        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_EXTRA_INFO;
        obj_property.property.obj_extra_info.client_provides_memory = FALSE;

        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_OBJECT_TIMEOUT;
        obj_property.property.obj_timeout.timeout = 500;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_HTTP_RESPONSE_HEADER_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_CLOSE_NOTIFICATION_REQUIRED;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_SOCKET_PARAMS;
        obj_property.property.ofs_http_socket_params.is_streaming_data = FALSE;
        if(Test_OFS_APIOfsSetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "APIOfsSetObjectProperty Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }


        /* open object */
        if(Test_OFS_ObjectOpenEx("OFS_065", indx, TEST_OFS_OBJECT_SIZE_1KB,
                &obj_tag, Test_OFS_Callback, OK) == NOT_OK)
        {
            printf("Naveen Test_OFS_ObjectOpenEx failed %s, %s, %d\n",
                        __FILE__, __FUNCTION__, __LINE__);

            status = NOT_OK;
            break;
        }

        obj_property.type = OFS_HTTP_HEADER_ENTRY;
        obj_property.property.one_header_entry.entry = content_len_hdr;
        obj_property.property.one_header_entry.entry_length = strlen((char *)content_len_hdr);
        obj_property.property.one_header_entry.value_length = &content_str_len;
        obj_property.property.one_header_entry.value = content_len_str;


        if(Test_OFS_APIOfsGetObjectProperty("OFS_065", indx,  &obj_tag,
                &obj_property, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        content_len = atoi((const char *)content_len_str);

        if(Test_OFS_ReadObjectHTTPScheme("OFS_065", indx, content_len,
                       &obj_tag, OK) == NOT_OK)
        {
            status = NOT_OK;
            break;
        }

        /* close object
        if(Test_OFS_ObjectCloseEx("OFS_065", indx, obj_tag, Test_OFS_Callback, OK) == NOT_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE," ",
                    "Test_OFS_ObjectCloseEx Failed [obj_tag] = [%u]",
                    obj_tag));
            status = NOT_OK;
            break;
        }*/

        status = OK;
    }while(FALSE);

    if( status != OK )
    {
        printf("Naveen status != OK   APIOfsObjectClose called %s, %s, %d\n",
                __FILE__, __FUNCTION__, __LINE__);

        /*cleanup steps */
        APIOfsObjectClose(obj_tag);
    }

    /* OFS exit */
    Test_OFS_Exit("OFS_082_HTTPAuthenticationForHTTPScheme", indx, status, OK);

    return (status);
}

/* HTTP SHEME END */



