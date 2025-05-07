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
*  Project Name             : NDS Core Droid
*  Task/Module Name         : FFS
*  File Name                : FFS_testcase.c
*  Author                   : Manjunath B
*  Originated               : 02/08/2010
*
*  Description              : FFS test cases
*
**************************************************************************/

/* ANSI includes */
#include <stdio.h>

/* General includes */
#include "type.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apiinit.h"
#include "apixdbg.h"
#include "api_ffs.h"
#include "api_cmm.h"


/* Intermodule includes */
#include "coredbg.h"

/* Intramodule includes */
#include "suite_ffs.h"


#define FFS_OPEN_FLAG       0             /* For Future use */
#define FFS_WRITE_FLAG      0             /* For Future use */
#define FFS_READ_FLAG       0             /* For Future use */
#define FFS_MAX_FILES       20            /*maximum number of files*/
#define SIZE_1KB            1024          /*Size 1KB*/
#define SIZE_1MB            1024*1024     /*Size 1MB*/
#define SIZE_256MB          256*SIZE_1MB  /*Size 256MB*/


/*******************************************************************************
*
*  Function Name   : FFS_TestCase_1
*
*  Description     : Test to check File creation in O_RDWR mode
*                               [PRE CONDITION]     : NONE
*                               [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS FFS_TestCase_1(ULONG testcase_id)
{
    FFS_ERROR ffs_status;
    STATUS    status    	= NOT_OK;
    ULONG     file_id;
    ULONG     file_size 	= SIZE_1MB;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "FFS_TestCase_1",
                      "Entry, testcase_id:[%u]", testcase_id));

    /*Creating a file in Read & Write mode */
    ffs_status = APIFFS_Open("testfile1.bin", O_RDWR,
                                file_size, TRUE, &file_id, FFS_OPEN_FLAG);
    if(ffs_status == FFS_ERR_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_1",
                          "APIFFS_Open - OK, file_id:[%u]", file_id));

        /*close file*/
        ffs_status = APIFFS_Close(file_id);
        if(ffs_status == FFS_ERR_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_1",
                              "APIFFS_Close - OK, ffs_status:[%u]", ffs_status));

            /*Delete file*/
            ffs_status = APIFFS_Delete("testfile1.bin");
            if(ffs_status == FFS_ERR_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_1",
                                  "APIFFS_Delete - Successful, ffs_status = [%d]", ffs_status));
                status = OK;

            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "FFS_TestCase_1",
                                  "APIFFS_Delete - FAILED, ffs_status:[%d]", ffs_status));
            }
        }
        else
        {
            /*Delete file*/
            APIFFS_Delete("testfile1.bin");
            DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "FFS_TestCase_1",
                              "APIFFS_Close - FAILED, ffs_status:[%d]", ffs_status));
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "FFS_TestCase_1",
                          "APIFFS_Open - FAILED, ffs_status:[%d]", ffs_status));
    }


    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_1",
                          "- SUCCESSFUL, status = %d", status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_1",
                          "- FAILED, status: %d\n", status));
    }

    return (status);

}



/*******************************************************************************
*
*  Function Name    : FFS_TestCase_2
*
*  Description      : Test to check File creation in O_WRONLY mode
*                              [PRE CONDITION]    : NONE
*                              [POST CONDITION]   : NONE
*
*  Parameters       : [IN] ULONG testcase_id, gives test case id.
*
*  Changes          : None.
*
*  Returns          : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS FFS_TestCase_2(ULONG testcase_id)
{
    FFS_ERROR ffs_status;
    STATUS    status    = NOT_OK;
    ULONG     file_id;
    ULONG     file_size = SIZE_1MB;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "FFS_TestCase_2",
                      "Entry, testcase_id:[%u]", testcase_id));

    /*Creating a file in Write mode */
    ffs_status = APIFFS_Open("testfile2.bin", O_WRONLY,
                            file_size, TRUE, &file_id, FFS_OPEN_FLAG);
    if(ffs_status == FFS_ERR_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_2",
                          "APIFFS_Open - OK, file_id:[%u]", file_id));

        /*close file*/
        ffs_status = APIFFS_Close(file_id);
        if(ffs_status == FFS_ERR_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_2",
                              "APIFFS_Close - OK, ffs_status:[%u]", ffs_status));

            /*Delete file*/
            ffs_status = APIFFS_Delete("testfile2.bin");
            if(ffs_status == FFS_ERR_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_2",
                                  "APIFFS_Delete - Successful, ffs_status = [%d]", ffs_status));
                status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "FFS_TestCase_2",
                                  "APIFFS_Delete - FAILED, ffs_status:[%d]", ffs_status));
            }
        }
        else
        {
            /*Delete the file*/
            APIFFS_Delete("testfile2.bin");
            DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "FFS_TestCase_2",
                             "APIFFS_Close - FAILED, APIFFS_Delete - Deletes file, ffs_status:[%d]", ffs_status));
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "FFS_TestCase_2",
                          "APIFFS_Open - FAILED, ffs_status:[%d]", ffs_status));
    }

    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_2",
                          "- SUCCESSFUL, status = %d", status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_2",
                          "- FAILED, status: %d\n", status));
    }

    return (status);
}



/*******************************************************************************
*
*  Function Name    : FFS_TestCase_3
*
*  Description      : Test to check File creation in O_RDONLY mode
**                             [PRE CONDITION]    : NONE
*                              [POST CONDITION]   : NONE
*
*  Parameters       : [IN] ULONG testcase_id, gives test case id.
*
*  Changes          : None.
*
*  Returns          : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS FFS_TestCase_3(ULONG testcase_id)
{
    FFS_ERROR ffs_status;
    STATUS    status    = NOT_OK;
    ULONG     file_id;
    ULONG     file_size = SIZE_1MB;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "FFS_TestCase_3",
                      "Entry, testcase_id:[%u]", testcase_id));

    /*Creating a file in Read mode */
    ffs_status = APIFFS_Open("testfile3.bin", O_RDONLY,
                            file_size, TRUE, &file_id, FFS_OPEN_FLAG);
    if(ffs_status == FFS_ERR_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_3",
                          "APIFFS_Open - Successful, file_id:[%u]", file_id));

        /*Close file*/
        ffs_status = APIFFS_Close(file_id);
        if(ffs_status == FFS_ERR_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_3",
                              "APIFFS_Close - OK, ffs_status:[%d]", ffs_status));

            /*Delete file*/
            ffs_status = APIFFS_Delete("testfile3.bin");
            if(ffs_status == FFS_ERR_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_3",
                                  "APIFFS_Delete - Successful, ffs_status:[%d]", ffs_status));
                status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "FFS_TestCase_3",
                                  "APIFFS_Delete - FAILED, ffs_status:[%d]", ffs_status));
            }
        }
        else
        {
            /*Delete file*/
            APIFFS_Delete("testfile3.bin");
            DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "FFS_TestCase_3",
                              "APIFFS_Close - FAILED, APIFFS_Delete - Deletes File, ffs_status:[%d]", ffs_status));

        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, "FFS_TestCase_3",
                          "APIFFS_Open - FAILED, ffs_status:[%d]", ffs_status));
    }


    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_3",
                          "- SUCCESSFUL, status = %d", status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_3",
                          "- FAILED, status: %d\n", status));
    }

    return (status);

}



/*******************************************************************************
*
*  Function Name     : FFS_TestCase_4
*
*  Description       : Test to check File read & write using O_RDWR mode
*                               [PRE CONDITION]   : NONE
*                               [POST CONDITION]  : NONE
*
*  Parameters        : [IN] ULONG testcase_id, gives test case id.
*
*  Changes           : None.
*
*  Returns           : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS FFS_TestCase_4(ULONG testcase_id)
{
    FFS_ERROR ffs_status;
    STATUS    status                    = NOT_OK;
    ULONG     file_id;
    ULONG     file_size                 = SIZE_1KB;
    UBYTE     *write_buffer             = NULL;
    UBYTE     *read_buffer              = NULL;
    ULONG     read_write_compare_status = OK;
    UBYTE     write_data                = 0;
    ULONG     count                     = 0;
    ULONG     read_length               = SIZE_1KB;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "FFS_TestCase_4",
                      "Entry, testcase_id:[%u]", testcase_id));

    /*Creating a file in Read and write mode with file size as 1MB*/
    ffs_status = APIFFS_Open("testfile4.bin", O_RDWR,
                            file_size, TRUE, &file_id, FFS_OPEN_FLAG);
    if(ffs_status == FFS_ERR_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_4",
                          "APIFFS_Open - Successful, file_id:[%u]", file_id));

        write_buffer = (UBYTE*)APIMalloc(file_size);

        if(write_buffer != NULL)
        {
            /*Assigning write_data into the write_buffer*/
            for(count = 0; count < file_size; count++)
            {
                write_buffer[count] = write_data++;
            }

            /*Write data*/
            ffs_status = APIFFS_Write(file_id, 0, write_buffer, file_size, FFS_WRITE_FLAG);
            if(ffs_status == FFS_ERR_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_4",
                                  "APIFFS_Write - Successful, ffs_status: [%d]", ffs_status));

                read_buffer = (UBYTE*)APIMalloc(file_size);
                if(read_buffer != NULL)
                {
                    /*Read data*/
                    ffs_status = APIFFS_Read(file_id, 0, read_buffer, &read_length);
                    if(ffs_status == FFS_ERR_OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_4",
                                          "APIFFS_Read -Successful, ffs_status:[%d]", ffs_status));

                        /*Comparision between read & write data*/
                        for(count = 0; count < file_size; count++)
                        {
                            if(write_buffer[count] != read_buffer[count])
                            {
                                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_4",
                                                   "FAILED: Read buffer & write buffer values doesn't match"));
                                read_write_compare_status = NOT_OK;
                            }
                        }

                        /*Deallocate read_buffer*/
                        APIFree(read_buffer);
                        /*Deallocate write_buffer*/
                        APIFree(write_buffer);
                        /*Close file*/
                        ffs_status = APIFFS_Close(file_id);
                        if(ffs_status == FFS_ERR_OK)
                        {
                            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_4",
                                              "APIFFS_Close -Successful, ffs_status:[%d]", ffs_status));

                            /*Delete file*/
                            ffs_status = APIFFS_Delete("testfile4.bin");
                            if(ffs_status == FFS_ERR_OK)
                            {
                                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_4",
                                                  "APIFFS_Delete -Successful, ffs_status:[%d]", ffs_status));
                            }
                            else
                            {
                                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_4",
                                                  "APIFFS_Delete -FAILED, file_status:[%u]", ffs_status));
                            }
                        }
                        else
                        {
                            APIFFS_Delete("testfile4.bin");
                            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_4",
                                              "APIFFS_Close -FAILED, file_status:[%u]", ffs_status));
                        }
                    }
                    else
                    {
                        /*Deallocate read_buffer*/
                        APIFree(read_buffer);
                        /*Deallocate write_buffer*/
                        APIFree(write_buffer);
                        /*Close file*/
                        APIFFS_Close(file_id);
                        /*Delete file*/
                        APIFFS_Delete("testfile4.bin");
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_4",
                                          "APIFFS_Read -FAILED, file_status:[%u]", ffs_status));
                    }
                }
                else
                {
                    /*Close file*/
                    APIFFS_Close(file_id);
                    /*Delete file*/
                    APIFFS_Delete("testfile4.bin");
                    /*Deallocate write_buffer*/
                    APIFree(write_buffer);
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_4",
                                      "APIMalloc - Failed, ffs_status:[%u]", ffs_status));
                }
            }
            else
            {
                /*Deallocate write_buffer*/
                APIFree(write_buffer);
                /*Close file*/
                APIFFS_Close(file_id);
                /*Delete file*/
                APIFFS_Delete("testfile4.bin");
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_4",
                                  "APIFFS_Write -FAILED, ffs_status:[%u]", ffs_status));
            }
        }
        else
        {
            /*Close file*/
            APIFFS_Close(file_id);
            /*Delete file*/
            APIFFS_Delete("testfile4.bin");
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_4",
                              "APIMalloc - Failed, ffs_status:[%u]", ffs_status));
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_4",
                          "APIFFS_Open -FAILED, ffs_status:[%u]", ffs_status));
    }


    if((ffs_status == FFS_ERR_OK) && (read_write_compare_status == OK))
    {
        status = OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_4",
                          "- SUCCESSFUL, status = %d", status));
    }
    else
    {
        status = NOT_OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_4",
                          "- FAILED, status: %d\n", status));
    }

    return (status);

}



/*******************************************************************************
*
*  Function Name    : FFS_TestCase_5
*
*  Description      : Test to check File Read and Write using O_WRONLY mode
*                             [PRE CONDITION]     :  NONE
*                             [POST CONDITION]    :  NONE
*
*  Parameters       : [IN] ULONG testcase_id, gives test case id.
*
*  Changes          : None.
*
*  Returns          : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS FFS_TestCase_5(ULONG testcase_id)
{
    FFS_ERROR ffs_status;
    STATUS    status        = NOT_OK;
    ULONG     file_id;
    ULONG     file_size     = SIZE_1KB;
    UBYTE     *write_buffer = NULL;
    UBYTE     *read_buffer  = NULL;
    UBYTE     write_data    = 0;
    ULONG     count         = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "FFS_TestCase_5",
                      "Entry, testcase_id:[%u]", testcase_id));

    /*Creating a file in Write mode with file size as 1KB*/
    ffs_status = APIFFS_Open("testfile5.bin", O_WRONLY,
                            file_size, TRUE, &file_id, FFS_OPEN_FLAG);
    if(ffs_status == FFS_ERR_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_5",
                          "APIFFS_Open - Successful, file_id:[%u]", file_id));

        write_buffer = (ULONG*)APIMalloc(file_size);
        if(write_buffer != NULL)
        {
            for(count = 0; count < file_size; count++)
            {
                write_buffer[count] = write_data++;
            }

            /*Write data*/
            ffs_status = APIFFS_Write(file_id, 0, write_buffer, file_size, FFS_WRITE_FLAG);
            if(ffs_status == FFS_ERR_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_5",
                                  "APIFFS_Write -Successful, file_status:[%u]", ffs_status));

                read_buffer = (ULONG*)APIMalloc(file_size);
                if(read_buffer != NULL)
                {
                    /*Read data*/
                    ffs_status = APIFFS_Read(file_id, 0, read_buffer, &file_size);
                    if(ffs_status == FFS_ERR_OPEN_MODE)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_5",
                                          "APIFFS_Read returns FFS_ERR_OPEN_MODE which is expected behavior"));
                        status = OK;

                        /*Deallocate read_buffer*/
                        APIFree(read_buffer);
                        /*Deallocate write_buffer*/
                        APIFree(write_buffer);

                        /*Close file*/
                        ffs_status = APIFFS_Close(file_id);
                        if(ffs_status == FFS_ERR_OK)
                        {
                            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_5",
                                              "APIFFS_Close -Successful, file_status:[%u]", ffs_status));

                            ffs_status = APIFFS_Delete("testfile5.bin");
                            if(ffs_status == FFS_ERR_OK)
                            {
                                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_5",
                                                  "APIFFS_Delete -Successful, file_status:[%u]", ffs_status));
                                status = OK;
                            }
                            else
                            {
                                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_5",
                                                  "APIFFS_Delete -FAILED, file_status:[%u]", ffs_status));
                            }
                        }
                        else
                        {
                            /*Deallocate read_buffer*/
                            APIFree(read_buffer);
                            /*Deallocate write_buffer*/
                            APIFree(write_buffer);
                            /*Delete file*/
                            APIFFS_Delete("testfile5.bin");
                            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_5",
                                              "APIFFS_Close -FAILED, file_status:[%u]", ffs_status));
                        }
                    }
                    else
                    {
                        /*Deallocate read_buffer*/
                        APIFree(read_buffer);
                        /*Deallocate write_buffer*/
                        APIFree(write_buffer);
                        /*Close file*/
                        APIFFS_Close(file_id);
                        /*Delete file*/
                        APIFFS_Delete("testfile5.bin");
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_5",
                                          "Testcase FAILED -return type doesnot match FFS_ERR_OPEN_MODE, file_status:[%u]", ffs_status));
                    }
                }
                else
                {
                    /*Deallocate write_buffer*/
                    APIFree(write_buffer);
                    /*Close file*/
                    APIFFS_Close(file_id);
                    /*Delete file*/
                    APIFFS_Delete("testfile5.bin");
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_5",
                                      "APIMalloc - Failed, file_status:[%u]", ffs_status));
                }
            }
            else
            {
                /*Deallocate write_buffer*/
                APIFree(write_buffer);
                /*Close file*/
                APIFFS_Close(file_id);
                /*Delete file*/
                APIFFS_Delete("testfile5.bin");
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_5",
                                  "APIFFS_Write -FAILED, file_status:[%u]", ffs_status));
            }
        }
        else
        {
            /*Close file*/
            APIFFS_Close(file_id);
            /*Delete file*/
            APIFFS_Delete("testfile5.bin");
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_5",
                              "APIMalloc - Failed, file_status:[%u]", ffs_status));
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_5",
                          "APIFFS_Open -FAILED, file_status:[%u]", ffs_status));
    }


    if ((status == OK) && (ffs_status == FFS_ERR_OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_5",
                          "- SUCCESSFUL, status = %d", status));
    }
    else
    {
        status = NOT_OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_5",
                          "- FAILED, status: %d\n", status));
    }

    return (status);

}



/*******************************************************************************
*
*  Function Name    : FFS_TestCase_6
*
*  Description      : Test to check File Read using O_RdONLY mode
*                     [PRE CONDITION]     : testfile5.bin should be created in test case5
*                     [POST CONDITION]    : NONE
*
*  Parameters       : [IN] ULONG testcase_id, gives test case id.
*
*  Changes          : None.
*
*  Returns          : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS FFS_TestCase_6(ULONG testcase_id)
{
    FFS_ERROR ffs_status;
    STATUS    status                    = NOT_OK;
    STATUS    read_write_compare_status = OK;
    ULONG     file_id;
    ULONG     file_size                 = SIZE_1KB ;
    UBYTE     *write_buffer             = NULL;
    UBYTE     *read_buffer              = NULL;
    ULONG     count;
    UBYTE     write_data;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "FFS_TestCase_6",
                      "Entry, testcase_id:[%u]", testcase_id));

     /*Creating a file in Write mode with file size as 1KB*/
    ffs_status = APIFFS_Open("testfile6.bin", O_WRONLY,
                            file_size, TRUE, &file_id, FFS_OPEN_FLAG);
    if(ffs_status == FFS_ERR_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_6",
                          "APIFFS_Open - Successful, file_id:[%u]", file_id));

        write_buffer = (ULONG*)APIMalloc(file_size);
        if(write_buffer != NULL)
        {
            for(count = 0; count < file_size; count++)
            {
                write_buffer[count] = write_data++;
            }

            /*Write data*/
            ffs_status = APIFFS_Write(file_id, 0, write_buffer, file_size, FFS_WRITE_FLAG);
            if(ffs_status == FFS_ERR_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_6",
                                  "APIFFS_Write -Successful, file_status:[%u]", ffs_status));

                ffs_status = APIFFS_Close(file_id);
                if(ffs_status == FFS_ERR_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_6",
                                      "APIFFS_Close -Successful, file_status:[%u]", ffs_status));
                }
                else
                {
                   /*Deallocate write_buffer*/
                   APIFree(write_buffer);
                   /*Delete file*/
                   APIFFS_Delete("testfile6.bin");
                   DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_6",
                                     "APIFFS_Close -FAILED, file_status:[%u]", ffs_status));
                }
            }
            else
            {
                /*Deallocate write_buffer*/
                APIFree(write_buffer);
                /*Close file*/
                APIFFS_Close(file_id);
                /*Delete file*/
                APIFFS_Delete("testfile6.bin");
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_6",
                                  "APIFFS_Write -FAILED, file_status:[%u]", ffs_status));
            }
        }
        else
        {
            /*Close file*/
            APIFFS_Close(file_id);
            /*Delete file*/
            APIFFS_Delete("testfile6.bin");
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_6",
                              "APIMalloc - Failed, file_status:[%u]", ffs_status));
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_6",
                         "APIFFS_Open -FAILED, file_status:[%u]", ffs_status));
    }

    /*Open a file using O_RDONLY mode*/
    ffs_status = APIFFS_Open("testfile6.bin", O_RDONLY,
                              file_size, FALSE, &file_id, FFS_OPEN_FLAG);

    if(ffs_status == FFS_ERR_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_6",
                          "APIFFS_Open - Successful, file_id:[%u]", file_id));

        read_buffer = (ULONG*)APIMalloc(file_size);
        if(read_buffer != NULL)
        {
            /*Read data*/
            ffs_status = APIFFS_Read(file_id, 0, read_buffer, &file_size);
            if(ffs_status == FFS_ERR_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_6",
                                  "APIFFS_Read -Successful"));

                /*Comparision between read & write data*/
                for(count = 0; count < file_size; count++)
                {
                    if(write_buffer[count] != read_buffer[count])
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_6",
                                          "FAILED: Read buffer & write buffer values doesn't match"));
                        read_write_compare_status = NOT_OK;
                    }
                }

                /*Deallocate read_buffer*/
                APIFree(read_buffer);
                /*Deallocate write_buffer*/
                APIFree(write_buffer);

                /*Close file*/
                ffs_status = APIFFS_Close(file_id);
                if(ffs_status == FFS_ERR_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_6",
                                      "APIFFS_Close -Successful, file_status:[%u]", ffs_status));

                    /*Delete file*/
                    ffs_status = APIFFS_Delete("testfile6.bin");
                    if(ffs_status == FFS_ERR_OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_6",
                                          "APIFFS_Delete -Successful, file_status:[%u]", ffs_status));
                        status = OK;
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_6",
                                          "APIFFS_Delete -FAILED, file_status:[%u]", ffs_status));
                    }
                }
                else
                {
                    /*Deallocate read_buffer*/
                    APIFree(read_buffer);
                    /*Deallocate write_buffer*/
                    APIFree(write_buffer);
                    /*Delete file*/
                    APIFFS_Delete("testfile6.bin");
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_6",
                                      "APIFFS_Close -FAILED, ffs_status:[%u]", ffs_status));
                }
            }
            else
            {
                /*Deallocate read_buffer*/
                APIFree(read_buffer);
                /*Close file*/
                APIFFS_Close(file_id);
                /*Delete file*/
                APIFFS_Delete("testfile6.bin");
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_6",
                                  "APIFFS_Read -FAILED, ffs_status:[%u]", ffs_status));
            }
        }
        else
        {
            /*Deallocate read_buffer*/
            APIFree(read_buffer);
            /*Close file*/
            APIFFS_Close(file_id);
            /*Delete file*/
            APIFFS_Delete("testfile6.bin");
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_6",
                              "APIMalloc - Failed, file_status:[%u]", ffs_status));

        }
    }
    else
    {
        /*Close file*/
        APIFFS_Close(file_id);
        /*Delete file*/
        APIFFS_Delete("testfile6.bin");
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_6",
                          "APIFFS_Open -FAILED, file_status:[%u]", ffs_status));
    }

    if ((status == OK) && (read_write_compare_status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_6",
                          "- SUCCESSFUL, status = %d", status));
    }
    else
    {
        status = NOT_OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_6",
                          "- FAILED, status: %d\n", status));
    }

    return (status);
}




/*******************************************************************************
*
*  Function Name    : FFS_TestCase_7
*
*  Description      : Test to check File Open to the Non existent file.
*                              [PRE CONDITION]     : NONE
*                              [POST CONDITION]    : NONE
*
*  Parameters       : [IN] ULONG testcase_id, gives test case id.
*
*  Changes          : None.
*
*  Returns          : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS FFS_TestCase_7(ULONG testcase_id)
{
    FFS_ERROR ffs_status;
    STATUS    status    = NOT_OK;
    ULONG     file_id;
    ULONG     file_size = SIZE_1KB;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "FFS_TestCase_7",
                      "Entry, testcase_id:[%u]", testcase_id));

    /*Opening a non existent file in Read & Write mode */
    ffs_status = APIFFS_Open("testfile7.bin", O_RDWR,
                            file_size, FALSE, &file_id, FFS_OPEN_FLAG);

    if(ffs_status == FFS_ERR_FILE_NOT_FOUND)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_7",
                          "APIFFS_Open returns FFS_ERR_FILE_NOT_FOUND which is expected behavior "));
        status =OK;
    }
    else
    {

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_7",
                          "TestCase FAILED: return type doesn't match FFS_ERR_FILE_NOT_FOUND , ffs_status = [%d]", ffs_status));
    }

    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_7",
                          "- SUCCESSFUL, status = %d", status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_7",
                          "- FAILED, status: %d\n", status));
    }

    return (status);

}



/*******************************************************************************
*
*  Function Name : FFS_TestCase_8
*
*  Description   : Test to check File creation with size 256MB.
*                           [PRE CONDITION]     : NONE
*                           [POST CONDITION]    : NONE
*
*  Parameters    : [IN] ULONG testcase_id, gives test case id.
*
*  Changes       : None.
*
*  Returns       : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS FFS_TestCase_8(ULONG testcase_id)
{
    FFS_ERROR ffs_status;
    STATUS    status    = NOT_OK;
    ULONG     file_id;
    ULONG     file_size = SIZE_256MB;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "FFS_TestCase_8",
                      "Entry, testcase_id:[%u]", testcase_id));

    /*Creating a file in Read & Write mode with file size as 256MB*/
    ffs_status = APIFFS_Open("testfile8.bin", O_RDWR,
                                file_size, TRUE, &file_id, FFS_OPEN_FLAG);
     if(ffs_status == FFS_ERR_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_8",
                          "APIFFS_Open Successfull, file_id = [%d]", file_id));
        /*Close file*/
        ffs_status = APIFFS_Close(file_id);
        if(ffs_status == FFS_ERR_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_8",
                              "APIFFS_Close -Successful, file_status:%u", ffs_status));
            /*Delete file*/
            ffs_status = APIFFS_Delete("testfile8.bin");
            if(ffs_status == FFS_ERR_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_8",
                                  "APIFFS_Delete - Successful, file_status:%u", ffs_status));
                status = OK;
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_8",
                                  "-APIFFS_Delete FAILED, ffs_status: %d", ffs_status));
            }
        }
        else
        {
           /*Delete file*/
           APIFFS_Delete("testfile8.bin");
           DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_8",
                             "APIFFS_Close -FAILED, ffs_status: %d", ffs_status));
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_8",
                          "APIFFS_Open - FAILED, ffs_status: %d", ffs_status));
    }


    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_8",
                          "SUCCESSFUL, status = %d", status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_8",
                          "FAILED, status = %d", status));
    }

    return (status);

}



/*******************************************************************************
*
*  Function Name   : FFS_TestCase_9
*
*  Description     : Test to check to Create a file which already exists
*                             [PRE CONDITION]     : NONE
*                             [POST CONDITION]    : NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS FFS_TestCase_9(ULONG testcase_id)
{
    FFS_ERROR ffs_status;
    STATUS    status    = NOT_OK;
    ULONG     file_id;
    ULONG     file_size = SIZE_1KB;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "FFS_TestCase_9",
                      "Entry, testcase_id:[%u]", testcase_id));

    /*Creating a file in Read & Write mode with file size 1KB*/
    ffs_status = APIFFS_Open("testfile9.bin", O_RDWR,
                                file_size, TRUE, &file_id, FFS_OPEN_FLAG);
    if(ffs_status == FFS_ERR_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_9",
                          "APIFFS_Open - Successful, file_id: [%u]", file_id));

        /*Creating a file which is alredy created*/
        ffs_status = APIFFS_Open("testfile9.bin", O_RDWR,
                                file_size, TRUE, &file_id, FFS_OPEN_FLAG);

        if(ffs_status == FFS_ERR_FILE_ALLREADY_OPENED)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_9",
                              "APIFFS_Open returns FFS_ERR_FILE_ALLREADY_OPENED which is expected behavior"));
            /*Close file*/
            ffs_status = APIFFS_Close(file_id);
            if(ffs_status == FFS_ERR_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_9",
                                  "APIFFS_Close -Successful, file_status:%u", ffs_status));
                 /*Delete file*/
                ffs_status = APIFFS_Delete("testfile9.bin");
                if(ffs_status == FFS_ERR_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_9",
                                      "APIFFS_Delete -Successful, ffs_status:[%u]", ffs_status));
                    status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_9",
                                        "APIFFS_Delete -FAILED, ffs_status:[%u]", ffs_status));
                }
            }
            else
            {
               /*Delete file*/
               APIFFS_Delete("testfile8.bin");
               DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_9",
                                 "APIFFS_Close -FAILED, ffs_status: %d", ffs_status));
            }
        }
        else
        {
            /*Close file*/
            APIFFS_Close(file_id);
            /*Delete file*/
            APIFFS_Delete("testfile9.bin");
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_9",
                              "TestCase FAILED, return type doesnot match FFS_ERR_FILE_ALLREADY_OPENED, ffs_status = [%d]",ffs_status));
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_9",
                          "APIFFS_Open -Failed, file_status:[%u]", ffs_status));
    }

    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_9",
                          "- SUCCESSFUL, status = %d", status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_9",
                          "- FAILED, status: %d\n", status));
    }

    return (status);

}



/*******************************************************************************
*
*  Function Name    : FFS_TestCase_10
*
*  Description      : Test to check creating more than 20 files
*                            [PRE CONDITION]     : NONE
*                            [POST CONDITION]    : NONE
*
*  Parameters       : [IN] ULONG testcase_id, gives test case id.
*
*  Changes          : None.
*
*  Returns          : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS FFS_TestCase_10(ULONG testcase_id)
{
    FFS_ERROR ffs_status;
    STATUS    status       = NOT_OK;
    ULONG     file_id;
    ULONG     file_size    = SIZE_1KB;
    UBYTE     file_count   = 0;
    UBYTE     delete_count = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "FFS_TestCase_10",
                        "Entry, testcase_id:[%u]", testcase_id));

    UBYTE *file_name[] = {"testfile10A.bin", "testfile10B.bin", "testfile10C.bin",
        "testfile10D.bin", "testfile10E.bin", "testfile10F.bin", "testfile10G.bin",
        "testfile10H.bin", "testfile10I.bin", "testfile10J.bin", "testfile10K.bin",
        "testfile10L.bin", "testfile10M.bin", "testfile10N.bin", "testfile10O.bin",
        "testfile10P.bin", "testfile10Q.bin", "testfile10R.bin", "testfile10S.bin",
        "testfile10T.bin","testfile10U.bin"};

     /*Creating 21 file in Read & Write mode with file size as 1KB*/
    for (file_count = 0; file_count <= FFS_MAX_FILES; file_count++)
    {
        ffs_status = APIFFS_Open(file_name[file_count], O_RDWR, file_size, TRUE,
                                    &file_id, FFS_OPEN_FLAG);

        if((ffs_status == FFS_ERR_MAX_OPEN_FILES_REACHED) && (file_count >= FFS_MAX_FILES))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_10",
                              "APIFFS_Open returns FFS_ERR_MAX_OPEN_FILES_REACHED which is expected behavior, file_status:[%u]", ffs_status));

            /*Delete 20 files which are created*/
            for (delete_count = 0; delete_count < FFS_MAX_FILES; delete_count++)
            {
              	ffs_status = APIFFS_Delete(file_name[delete_count]);
                if(ffs_status == FFS_ERR_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_10",
                                      "APIFFS_Delete -Successful"));
                    status = OK;
                }
                else
                {
                     DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_10",
                                        "APIFFS_Delete -FAILED, file_status:[%u]", ffs_status));
                }
            }
       }

    }

    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_10",
                          "- SUCCESSFUL, status = %d", status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_10",
                          "- FAILED, status: %d\n", status));
    }

    return (status);

}



/*******************************************************************************
*
*  Function Name    : FFS_TestCase_11
*
*  Description      : Test to check File Open which is already opened
*                             [PRE CONDITION]     : NONE
*                             [POST CONDITION]    : NONE
*
*  Parameters       : [IN] ULONG testcase_id, gives test case id.
*
*  Changes          : None.
*
*  Returns          : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS FFS_TestCase_11(ULONG testcase_id)
{
    FFS_ERROR ffs_status;
    STATUS    status    = NOT_OK;
    ULONG     file_id;
    ULONG     file_size = SIZE_1KB;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "FFS_TestCase_11",
                      "Entry, testcase_id:[%u]", testcase_id));

    /*Creating a file in Read & Write mode with file size as 1KB*/
    ffs_status = APIFFS_Open("testfile11.bin", O_RDWR,
                                file_size, TRUE, &file_id, FFS_OPEN_FLAG);
    if(ffs_status == FFS_ERR_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_11",
                          "APIFFS_Open -Successful, file_id: [%u]", file_id));

        /*Opening a file which already opened*/
        ffs_status = APIFFS_Open("testfile11.bin", O_RDWR,
                                file_size, FALSE, &file_id, FFS_OPEN_FLAG);

        if(ffs_status == FFS_ERR_FILE_ALLREADY_OPENED)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_11",
                              "APIFFS_Open returns FFS_ERR_FILE_ALLREADY_OPENED which is an expected behavior"));
            status =OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_11",
                              "Testcase FAILED -return type doesnot match FFS_ERR_FILE_ALLREADY_OPENED, file_status:[%u]", ffs_status));
        }


        /*Close file*/
        ffs_status = APIFFS_Close(file_id);
        if(ffs_status == FFS_ERR_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_11",
                              "APIFFS_Close -Successful, file_status:%u", ffs_status));
             /*Delete file*/
            ffs_status = APIFFS_Delete("testfile11.bin");
            if(ffs_status == FFS_ERR_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_11",
                                  "APIFFS_Delete -Successful, ffs_status:[%u]", ffs_status));
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_11",
                                    "APIFFS_Delete -FAILED, ffs_status:[%u]", ffs_status));
            }
        }
        else
        {
           /*Delete file*/
           APIFFS_Delete("testfile8.bin");
           DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_11",
                             "APIFFS_Close -FAILED, ffs_status: %d", ffs_status));
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_11",
                          "APIFFS_Open -Failed, file_status:[%u]", ffs_status));
    }

    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_11",
                          "- SUCCESSFUL, status: %d", status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_11",
                          "- FAILED, status: %d\n", status));
    }

    return (status);

}



/*******************************************************************************
*
*  Function Name    : FFS_TestCase_12
*
*  Description      : Test to check Create a file with File Name as NULL
**                            [PRE CONDITION]     : NONE
*                              [POST CONDITION]   : NONE
*
*  Parameters       : [IN] ULONG testcase_id, gives test case id.
*
*  Changes          : None.
*
*  Returns          : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS FFS_TestCase_12(ULONG testcase_id)
{
    FFS_ERROR ffs_status;
    STATUS    status    = NOT_OK;
    ULONG     file_id;
    ULONG     file_size = SIZE_1KB;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "FFS_TestCase_12",
                      "Entry, testcase_id:[%u]", testcase_id));

    /*Creating a file "NULL" in Read & Write mode with file size 1KB*/
    ffs_status = APIFFS_Open(NULL, O_RDWR,
                                file_size, TRUE, &file_id, FFS_OPEN_FLAG);

    if(ffs_status == FFS_ERR_PARAMETER)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_12",
                          "APIFFS_Open returns FFS_ERR_PARAMETER which is an expected behavior"));
        status =OK;
    }
    else
    {

        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_12",
                          "- FAILED, return type doesnot match FFS_ERR_PARAMETER, ffs_status: %d\n", ffs_status));
        status = NOT_OK;
    }

    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_12",
                          "- SUCCESSFUL, status = %d", status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_12",
                          "- FAILED, status = %d\n", status));
    }

    return (status);

}



/*******************************************************************************
*
*  Function Name    : FFS_TestCase_13
*
*  Description      : Test to check Read before writing
*                           [PRE CONDITION]     : NONE
*                           [POST CONDITION]    : NONE
*
*  Parameters       : [IN] ULONG testcase_id, gives test case id.
*
*  Changes          : None.
*
*  Returns          : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS FFS_TestCase_13(ULONG testcase_id)
{
    FFS_ERROR ffs_status;
    STATUS    status        = NOT_OK;
    ULONG     file_id;
    ULONG     file_size     = SIZE_1KB;
    UBYTE     *write_buffer = NULL;
    UBYTE     *read_buffer  = NULL;
    UBYTE     read_length   = SIZE_1KB;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "FFS_TestCase_13",
                      "Entry, testcase_id:[%u]", testcase_id));

    /*Creating a file in Read and write mode with file size as 1KB*/
    ffs_status = APIFFS_Open("testfile13.bin", O_RDWR,
                            file_size, TRUE, &file_id, FFS_OPEN_FLAG);

    if(ffs_status == FFS_ERR_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_13",
                          "APIFFS_Open - Successful, file_id:[%u]", file_id));

        read_buffer = (UBYTE*)APIMalloc(file_size);
        if(read_buffer != NULL)
        {
            /*Read File before write*/
            ffs_status = APIFFS_Read(file_id, 0, read_buffer, &read_length);
            if(ffs_status == FFS_ERR_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_13",
                                  "APIFFS_Read - FFS_ERR_OK, ffs_status: %d",ffs_status));

                 /*Deallocate read_buffer*/
                 APIFree(read_buffer);

                 /*Close file*/
                ffs_status = APIFFS_Close(file_id);
                 if(ffs_status == FFS_ERR_OK)
                 {
                    ffs_status = APIFFS_Delete("testfile13.bin");
                    if(ffs_status == FFS_ERR_OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_13",
                                          "APIFFS_Delete - Successful, ffs_status = [%d]", ffs_status));
                        status = OK;
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_13",
                                          "APIFFS_Delete - FAILED, ffs_status = [%d]", ffs_status));
                    }
                 }
                 else
                 {
                    APIFFS_Delete("testfile13.bin");
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_13",
                                      "APIFFS_Close - FAILED, ffs_status = [%d]", ffs_status));
                 }
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_13",
                                  "TestCase FAILED,Return type ffs_status = [%d]", ffs_status ));

                /*Deallocate read_buffer*/
                APIFree(read_buffer);
                /*Close file*/
                APIFFS_Close(file_id);
                /*Delete file*/
                APIFFS_Delete("testfile13.bin");
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_13",
                                  "APIMalloc - Failed, ffs_status = [%d]", ffs_status));

            }
        }
        else
        {
            /*Close file*/
            APIFFS_Close(file_id);
            /*Delete file*/
            APIFFS_Delete("testfile13.bin");
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_13",
                              "APIMalloc - Failed, ffs_status = [%d]", ffs_status));
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_13",
                          "APIFFS_Open -FAILED, file_status:[%u]", ffs_status));
    }

    if((status == OK))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_13",
                          "- SUCCESSFUL, status = %d", status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_13",
                          "- FAILED, status = %d\n", status));
    }

    return (status);

}



/*******************************************************************************
*
*  Function Name    : FFS_TestCase_14
*
*  Description      : Test to check File write using RDONLY Mode
*                             [PRE CONDITION]      : NONE
*                             [POST CONDITION]     : NONE
*
*  Parameters       : [IN] ULONG testcase_id, gives test case id.
*
*  Changes          : None.
*
*  Returns          : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS FFS_TestCase_14(ULONG testcase_id)
{
    FFS_ERROR ffs_status;
    STATUS    status        = NOT_OK;
    ULONG     file_id;
    ULONG     file_size     = SIZE_1KB;
    UBYTE     *write_buffer = NULL;
    UBYTE     write_data    = 0;
    ULONG     count;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "FFS_TestCase_14",
                      "Entry, testcase_id:[%u]", testcase_id));

    /*Creating a file in O_RDONLY mode with file size as 1KB*/
    ffs_status = APIFFS_Open("testfile14.bin", O_RDONLY,
                            file_size, TRUE, &file_id, FFS_OPEN_FLAG);

    if(ffs_status == FFS_ERR_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_14",
                          "APIFFS_Open - Successful, file_id:[%u]", file_id));

        write_buffer = (ULONG*)APIMalloc(file_size);
        if(write_buffer != NULL)
        {
            for(count = 0; count < file_size; count++)
            {
                    write_buffer[count] = write_data++;
            }

            /*Writing data in O_RDONLY mode*/
            ffs_status = APIFFS_Write(file_id, 0, write_buffer, file_size, FFS_WRITE_FLAG);

            if(ffs_status == FFS_ERR_OPEN_MODE)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_14",
                                  "APIFFS_Write returns FFS_ERR_OPEN_MODE which is expected behavior,ffs_status = [%d]", ffs_status));

                status = OK;

                /*Deallocate write_buffer*/
                APIFree(write_buffer);
                /*Close file*/
                ffs_status = APIFFS_Close(file_id);
                if(ffs_status == FFS_ERR_OK)
                {
                    /*Delete File*/
                    ffs_status = APIFFS_Delete("testfile14.bin");
                    if(ffs_status == FFS_ERR_OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase14",
                                          "APIFFS_Delete - Successful, ffs_status = [%d]", ffs_status));
                        status = OK;
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase14",
                                          "APIFFS_Delete - FAILED, ffs_status = [%d]", ffs_status));
                    }
                }
                else
                {
                    /*Delete File*/
                    APIFFS_Delete("testfile14.bin");
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase14",
                                      "APIFFS_Close - FAILED, ffs_status = [%d]", ffs_status));
                }

            }
            else
            {
                /*Deallocate write_buffer*/
                APIFree(write_buffer);
                /*Close file*/
                APIFFS_Close(file_id);
                /*Delete File*/
                APIFFS_Delete("testfile14.bin");
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_14",
                                  "TestCase FAILED, return type doesnot match FFS_ERR_OPEN_MODE, file_status:[%u]", ffs_status));
            }
        }
        else
        {
            /*Close file*/
            APIFFS_Close(file_id);
            /*Delete file*/
            APIFFS_Delete("testfile14.bin");
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_14",
                              "APIMalloc - Failed,file_status:[%u]", ffs_status));
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_14",
                          "APIFFS_Open -FAILED, file_status:[%u]", ffs_status));
    }

    if (status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_14",
                          "- SUCCESSFUL, status = %d", status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_14",
                          "- FAILED, status = %d\n", status));
    }

    return (status);

}



/*******************************************************************************
*
*  Function Name    : FFS_TestCase_15
*
*  Description      : Test to check File write with offset value greater than length
*                              [PRE CONDITION]     : NONE
*                              [POST CONDITION]    : NONE
*
*  Parameters       : [IN] ULONG testcase_id, gives test case id.
*
*  Changes          : None.
*
*  Returns          : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS FFS_TestCase_15(ULONG testcase_id)
{
    FFS_ERROR ffs_status;
    STATUS    status        = NOT_OK;
    ULONG     file_id;
    ULONG     file_size     = SIZE_1KB;
    UBYTE     *write_buffer = NULL;
    UBYTE     write_data    = 0;
    ULONG     count;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "FFS_TestCase_15",
                      "Entry, testcase_id:[%u]", testcase_id));

    /*Creating a file in 0_WRONLY mode with file size as 1KB*/
    ffs_status = APIFFS_Open("testfile15.bin", O_WRONLY,
                            file_size, TRUE, &file_id, FFS_OPEN_FLAG);

    if(ffs_status == FFS_ERR_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_15",
                          "APIFFS_Open - Successful, file_id:[%u]", file_id));

        /*Assigning data into the write_buffer */
        write_buffer = (ULONG*)APIMalloc(file_size);
        if(write_buffer != NULL)
        {

            for(count = 0; count < file_size; count++)
            {
                    write_buffer[count] = write_data++;
            }

            /*Writing data where offset value greater than lenght*/
            ffs_status = APIFFS_Write(file_id, (SIZE_1KB + 10), write_buffer, file_size, FFS_WRITE_FLAG);

            if(ffs_status == FFS_ERR_END_OF_FILE)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_15",
                                  "APIFFS_Write returns FFS_ERR_END_OF_FILE which is expected behavior, ffs_status:[%u]", ffs_status));

                status = OK;
                /*Deallocate write_buffer*/
                APIFree(write_buffer);

                /*Close file*/
                ffs_status = APIFFS_Close(file_id);
                if(ffs_status == FFS_ERR_OK)
                {
                    /*Delete File*/
                    ffs_status = APIFFS_Delete("testfile15.bin");
                    if(ffs_status == FFS_ERR_OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase15",
                                          "APIFFS_Delete - Successful, ffs_status = [%d]", ffs_status));
                        status = OK;
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase15",
                                          "APIFFS_Delete - FAILED, ffs_status = [%d]", ffs_status));
                    }
                }
                else
                {
                    /*Delete File*/
                    APIFFS_Delete("testfile15.bin");
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase15",
                                      "APIFFS_Close - FAILED, ffs_status = [%d]", ffs_status));
                }
            }
            else
            {
                /*Deallocate write_buffer*/
                APIFree(write_buffer);
                /*Close file*/
                APIFFS_Close(file_id);
                /*Delete File*/
                APIFFS_Delete("testfile15.bin");
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_15",
                                  "TestCase FAILED, ffs_status = [%d]", ffs_status));
            }
        }
        else
        {
            /*Close file*/
            APIFFS_Close(file_id);
            /*Delete File*/
            APIFFS_Delete("testfile15.bin");
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_15",
                              "APIMalloc - Failed"));
            status = NOT_OK;
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_15",
                          "APIFFS_Open -FAILED, file_status:[%u]", ffs_status));
    }

    if (status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_15",
                          "- SUCCESSFUL, status =[%d]", status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_15",
                          "- FAILED, status =[%d]", status));
    }

    return (status);

}



/*******************************************************************************
*
*  Function Name    : FFS_TestCase_16
*
*  Description      : Test to check File write which doesn't exists
*                               [PRE CONDITION]     : NONE
*                               [POST CONDITION]    : NONE
*
*  Parameters       : [IN] ULONG testcase_id, gives test case id.
*
*  Changes          : None.
*
*  Returns          : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS FFS_TestCase_16(ULONG testcase_id)
{
    FFS_ERROR ffs_status;
    STATUS    status        = NOT_OK;
    ULONG     file_id;
    ULONG     file_size     = SIZE_1KB;
    UBYTE     *write_buffer = NULL;
    UBYTE     write_data    = 0;
    ULONG     count;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "FFS_TestCase_16",
                      "Entry, testcase_id:[%u]", testcase_id));

    /*Creating a file in Write mode with file size as 1KB*/
    ffs_status = APIFFS_Open("testfile16.bin", O_WRONLY,
                            file_size, TRUE, &file_id, FFS_OPEN_FLAG);

    if(ffs_status == FFS_ERR_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_16",
                          "APIFFS_Open - Successful, file_id:[%u]", file_id));

        write_buffer = (ULONG*)APIMalloc(file_size);
        if(write_buffer != NULL)
        {

            for(count = 0; count < file_size; count++)
            {
                    write_buffer[count] = write_data++;
            }

            /*Write Data*/
            ffs_status = APIFFS_Write(file_id, 0, write_buffer, file_size, FFS_WRITE_FLAG);
            if(ffs_status == FFS_ERR_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_16",
                                  "APIFFS_Write -Successful, file_status:[%u]", ffs_status));
                /*Close File*/
                ffs_status = APIFFS_Close(file_id);
                if(ffs_status == FFS_ERR_OK)
                {
                    /*Delete File*/
                    ffs_status = APIFFS_Delete("testfile16.bin");
                    if(ffs_status == FFS_ERR_OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_16",
                                          "APIFFS_Delete -Successful, file_status:[%u]", ffs_status));

                        /*Writing data after Delete*/
                        ffs_status = APIFFS_Write(file_id, 0, write_buffer, file_size, FFS_WRITE_FLAG);
                        if(ffs_status == FFS_ERR_FILE_NOT_FOUND)
                        {
                            /*Deallocate write_buffer*/
                            APIFree(write_buffer);
                            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_16",
                                              "APIFFS_Write return FFS_ERR_FILE_NOT_FOUND , file_status:[%u]", ffs_status));
                            status = OK;
                        }
                        else
                        {
                            /*Deallocate write_buffer*/
                            APIFree(write_buffer);
                            /*Close file*/
                            APIFFS_Close(file_id);
                            /*Delete File*/
                            APIFFS_Delete("testfile16.bin");
                            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_16",
                                              "TestCase FAILED, return type doesnot match FFS_ERR_FILE_NOT_FOUND, ffs_status:[%u]", ffs_status));
                        }
                    }
                    else
                    {
                        /*Deallocate write_buffer*/
                        APIFree(write_buffer);
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_16",
                                          "APIFFS_Delete -FAILED, ffs_status:[%u]", ffs_status));
                    }
                }
                else
                {
                    /*Deallocate write_buffer*/
                    APIFree(write_buffer);
                    /*Delete File*/
                    APIFFS_Delete("testfile16.bin");
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_16",
                                      "APIFFS_Close -FAILED, ffs_status:[%u]", ffs_status));
                }
            }
            else
            {
                /*Deallocate write_buffer*/
                APIFree(write_buffer);
                /*Close file*/
                APIFFS_Close(file_id);
                /*Delete File*/
                APIFFS_Delete("testfile16.bin");
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_16",
                                  "APIFFS_Write -FAILED, ffs_status:[%u]", ffs_status));
            }
        }
        else
        {
            /*Close file*/
            APIFFS_Close(file_id);
            /*Delete File*/
            APIFFS_Delete("testfile16.bin");
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_16",
                              "APIMalloc - Failed, ffs_status:[%u]", ffs_status));
        }

    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_16",
                          "APIFFS_Open -FAILED, file_status:[%u]", ffs_status));
    }

    if (status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_16",
                          "- SUCCESSFUL, status = %d", status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_16",
                          "- FAILED, status = %d\n", status));
    }

    return (status);

}




/*******************************************************************************
*
*  Function Name    : FFS_TestCase_17
*
*  Description      : Test to check File write with offset value within the length
*                               [PRE CONDITION]     : NONE
*                               [POST CONDITION]    : NONE
*
*  Parameters       : [IN] ULONG testcase_id, gives test case id.
*
*  Changes          : None.
*
*  Returns          : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS FFS_TestCase_17(ULONG testcase_id)
{
    FFS_ERROR ffs_status;
    STATUS    status                    = NOT_OK;
    ULONG     file_id;
    ULONG     file_size                 = SIZE_1KB;
    UBYTE     *write_buffer             = NULL;
    UBYTE     *read_buffer              = NULL;
    ULONG     read_write_compare_status = OK;
    UBYTE     write_data                = 0;
    ULONG     count;
    ULONG     read_length               = 100;
    ULONG     write_length              = 100;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "FFS_TestCase_17",
                      "Entry, testcase_id:[%u]", testcase_id));

    /*Creating a file in Read and write mode with file size as 1KB*/
    ffs_status = APIFFS_Open("testfile17.bin", O_RDWR,
                            file_size, TRUE, &file_id, FFS_OPEN_FLAG);

    if(ffs_status == FFS_ERR_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_17",
                          "APIFFS_Open - Successful, file_id:[%u]", file_id));

        write_buffer = (UBYTE*)APIMalloc(file_size);
        if(write_buffer!= NULL)
        {
            for(count = 0; count < 100; count++)
            {
                write_buffer[count] = write_data++;
            }

            /*Writing Data where offset value within the write length*/
            ffs_status = APIFFS_Write(file_id, 500, write_buffer, write_length, FFS_WRITE_FLAG);

            if(ffs_status == FFS_ERR_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_17",
                                  "APIFFS_Write -Successful"));

                read_buffer = (UBYTE*)APIMalloc(file_size);
                if(read_buffer != NULL)
                {
                    /*Read Data where offset value within the read length*/
                    ffs_status = APIFFS_Read(file_id, 500, read_buffer, &read_length);

                    if(ffs_status == FFS_ERR_OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_17",
                                          "APIFFS_Read -Successful"));

                        for(count = 0; count < 100 ; count++)
                        {
                            if(write_buffer[count]!= read_buffer[count])
                            {
                                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_17",
                                                  "FAILED: Read buffer & write buffer values doesn't match"));

                                read_write_compare_status = NOT_OK;
                            }

                        }

                        /*Deallocate read_buffer*/
                        APIFree(read_buffer);
                        /*Deallocate write_buffer*/
                        APIFree(write_buffer);

                        /*Close File*/
                        ffs_status = APIFFS_Close(file_id);
                        if(ffs_status == FFS_ERR_OK)
                        {
                            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_17",
                                              "APIFFS_Close -Successful, file_status:[%u]", ffs_status));

                            /*Delete File*/
                            ffs_status = APIFFS_Delete("testfile17.bin");
                            if(ffs_status == FFS_ERR_OK)
                            {
                                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_17",
                                                  "APIFFS_Delete -Successful, file_status:[%u]", ffs_status));
                            }
                            else
                            {
                                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_17",
                                                  "APIFFS_Delete -FAILED, file_status:[%u]", ffs_status));
                            }
                        }
                        else
                        {
                            /*Delete File*/
                            APIFFS_Delete("testfile17.bin");
                            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_17",
                                              "APIFFS_Close -FAILED, file_status:[%u]", ffs_status));
                        }
                    }
                    else
                    {
                        /*Deallocate read_buffer*/
                        APIFree(read_buffer);
                        /*Deallocate write_buffer*/
                        APIFree(write_buffer);
                        /*Close File*/
                        APIFFS_Close(file_id);
                        /*Delete file*/
                        APIFFS_Delete("testfile17.bin");
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_17",
                                          "APIFFS_Read -FAILED,file_status:[%u]", ffs_status));
                    }
                }
                else
                {
                    /*Deallocate write_buffer*/
                    APIFree(write_buffer);
                    /*Close File*/
                    APIFFS_Close(file_id);
                    /*Delete File*/
                    APIFFS_Delete("testfile17.bin");
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_17",
                                      "APIMalloc - Failed, file_status:[%u]", ffs_status));
                }
            }
            else
            {
                /*Deallocate write_buffer*/
                APIFree(write_buffer);
                /*Close File*/
                APIFFS_Close(file_id);
                /*Delete File*/
                APIFFS_Delete("testfile17.bin");
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_17",
                                  "APIFFS_Write -FAILED, APIFFS_Delete - deletes file, file_status:[%u]", ffs_status));
            }
        }
        else
        {
            /*Close File*/
            APIFFS_Close(file_id);
            /*Delete File*/
            APIFFS_Delete("testfile17.bin");
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_17",
                              "APIMalloc - Failed, file_status:[%u]", ffs_status));
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_17",
                          "APIFFS_Open -FAILED, file_status:[%u]", ffs_status));
    }

    if((ffs_status == FFS_ERR_OK) && (read_write_compare_status == OK))
    {
        status = OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_17",
                          "- SUCCESSFUL, status: %d", status));
    }
    else
    {
        status = NOT_OK;
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_17",
                          "- FAILED, status: %d\n", status));
    }

    return (status);

}



/*******************************************************************************
*
*  Function Name    : FFS_TestCase_18
*
*  Description      : Test to check File read which doesn't exists
*                               [PRE CONDITION]     : NONE
*                               [POST CONDITION]    : NONE
*
*  Parameters       : [IN] ULONG testcase_id, gives test case id.
*
*  Changes          : None.
*
*  Returns          : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS FFS_TestCase_18(ULONG testcase_id)
{
    FFS_ERROR ffs_status;
    STATUS    status        = NOT_OK;
    ULONG     file_id;
    ULONG     file_size     = SIZE_1KB;
    UBYTE     *write_buffer = NULL;
    UBYTE     *read_buffer  = NULL;
    UBYTE     read_length   = SIZE_1KB;
    UBYTE     write_data    = 0;
    ULONG     count;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "FFS_TestCase_18",
                      "Entry, testcase_id:[%u]", testcase_id));

    /*Creating a file in Write mode with file size as 1KB*/
    ffs_status = APIFFS_Open("testfile18.bin", O_WRONLY,
                            file_size, TRUE, &file_id, FFS_OPEN_FLAG);
    if(ffs_status == FFS_ERR_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_18",
                          "APIFFS_Open - Successful, file_id:[%u]", file_id));

        write_buffer = (ULONG*)APIMalloc(file_size);
        if(write_buffer != NULL)
        {
            for(count = 0; count < file_size; count++)
            {
                write_buffer[count] = write_data++;
            }

            /*Write data*/
            ffs_status = APIFFS_Write(file_id, 0, write_buffer, file_size, FFS_WRITE_FLAG);
            if(ffs_status == FFS_ERR_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_18",
                                  "APIFFS_Write -Successful"));

                /*Deallocate write_buffer*/
                APIFree(write_buffer);
                /*Close file*/
                ffs_status = APIFFS_Close(file_id);
                if(ffs_status == FFS_ERR_OK)
                {
                    /*Delete File*/
                    ffs_status = APIFFS_Delete("testfile18.bin");

                    if(ffs_status == FFS_ERR_OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_18",
                                          "APIFFS_Delete -Successful"));
                        read_buffer = (ULONG*)APIMalloc(file_size);
                        if(read_buffer != NULL)
                        {
                            /*Reading the data after delete*/
                            ffs_status = APIFFS_Read(file_id, 0, read_buffer, &read_length);

                            if(ffs_status == FFS_ERR_FILE_NOT_FOUND)
                            {
                                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_18",
                                                  "APIFFS_READ return FFS_ERR_FILE_NOT_FOUND,  file_status:[%u]", ffs_status));
                                /*Deallocate read_buffer*/
                                APIFree(read_buffer);
                                status = OK;
                            }
                            else
                            {
                                /*Deallocate read_buffer*/
                                APIFree(read_buffer);
                                /*Close file*/
                                APIFFS_Close(file_id);
                                /*Delete File*/
                                APIFFS_Delete("testfile18.bin");
                                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_18",
                                                  "TestCase FAILED, return type doesn't match FFS_ERR_FILE_NOT_FOUND, ffs_status:[%u]", ffs_status));
                            }
                        }
                        else
                        {
                            /*Close file*/
                            APIFFS_Close(file_id);
                            /*Delete File*/
                            APIFFS_Delete("testfile18.bin");
                            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_18",
                                              "APIMalloc - Failed, file_status:[%u]", ffs_status));
                        }
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_18",
                                          "APIFFS_Delete -FAILED, file_status:[%u]", ffs_status));
                    }
                }
                else
                {
                    /*Delete File*/
                    APIFFS_Delete("testfile18.bin");
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_18",
                                      "APIFFS_Close -FAILED, file_status:[%u]", ffs_status));
                }
            }
            else
            {
                /*Deallocate write_buffer*/
                APIFree(write_buffer);
                /*Close file*/
                APIFFS_Close(file_id);
                /*Delete File*/
                APIFFS_Delete("testfile18.bin");
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_18",
                                  "APIFFS_Write -FAILED, APIFFS_Delete - deletes file, file_status:[%u]", ffs_status));
            }
        }
        else
        {
            /*Close file*/
            APIFFS_Close(file_id);
            /*Delete File*/
            APIFFS_Delete("testfile18.bin");
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_18",
                              "APIMalloc - Failed,  file_status:[%u]", ffs_status));
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_18",
                          "APIFFS_Open -FAILED, file_status:[%u]", ffs_status));
    }

    if (status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_18",
                          "- SUCCESSFUL, status: %d", status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_18",
                          "- FAILED, status: %d\n", status));
    }

    return (status);

}



/*******************************************************************************
*
*  Function Name    : FFS_TestCase_19
*
*  Description      : Test to check Deleting the non existent file.
*                             [PRE CONDITION]     : NONE
*                             [POST CONDITION]    : NONE
*
*  Parameters       : [IN] ULONG testcase_id, gives test case id.
*
*  Changes          : None.
*
*  Returns          : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS FFS_TestCase_19(ULONG testcase_id)
{
    FFS_ERROR ffs_status;
    STATUS    status    = NOT_OK;
    ULONG     file_id;
    ULONG     file_size = SIZE_1KB;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "FFS_TestCase_19",
                      "Entry, testcase_id:[%u]", testcase_id));

    /*Creating a file  in Read & Write mode with file size 1KB*/
    ffs_status = APIFFS_Open("testfile19.bin", O_RDWR,
                              file_size, TRUE, &file_id, FFS_OPEN_FLAG);
    if(ffs_status == FFS_ERR_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_19",
                          "APIFFS_Open Successful"));

        ffs_status = APIFFS_Close(file_id);
        if(ffs_status == FFS_ERR_OK)
        {
            /*Delete File*/
            ffs_status = APIFFS_Delete("testfile19.bin");
            if(ffs_status == FFS_ERR_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase19",
                                  "APIFFS_Delete- Successful, ffs_status = [%u]",ffs_status));

                /*Deleing the non existent file*/
                ffs_status = APIFFS_Delete("testfile19.bin");
                if(ffs_status == FFS_ERR_FILE_NOT_FOUND)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase19",
                                      "APIFFS_Delete returns FFS_ERR_FILE_NOT_FOUNDwhich is expected behavior"));
                    status = OK;
                }
                else
                {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase19",
                                  "TestCase FAILED, Return type doesn't match with FFS_ERR_FILE_NOT_FOUND, ffs_status [%d]",ffs_status));
                }
            }
            else
            {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase19",
                              "APIFFS_Delete FAILED, ffs_status = [%u]",ffs_status));
            }
        }
        else
        {
            APIFFS_Delete("testfile19.bin");
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase19",
                              "APIFFS_Close FAILED, ffs_status = [%u]",ffs_status));
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_19",
                          "APIFFS_Open -FAILED, ffs_status = [%u]",ffs_status));
    }

    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_19",
                          "- SUCCESSFUL, status = %d", status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_19",
                          "- FAILED, status = %u", status));
    }

    return (status);

}



/*******************************************************************************
*
*  Function Name    : FFS_TestCase_20
*
*  Description      : Test to check Delete a file with File Name as NULL
**                           [PRE CONDITION]     : NONE
*                            [POST CONDITION]    : NONE
*
*  Parameters       : [IN] ULONG testcase_id, gives test case id.
*
*  Changes          : None.
*
*  Returns          : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS FFS_TestCase_20(ULONG testcase_id)
{
    FFS_ERROR ffs_status;
    STATUS    status    = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "FFS_TestCase_20",
                      "Entry, testcase_id:[%u]", testcase_id));

    /*Delete a file "NULL" */
    ffs_status = APIFFS_Delete(NULL);

    if(ffs_status == FFS_ERR_PARAMETER)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_20",
                          "APIFFS_Delete returns FFS_ERR_PARAMETER which is expected behavior"));
        status = OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_20",
                          "return type doesn't match FFS_ERR_PARAMETER, ffs_status [%d]", ffs_status));
        status = NOT_OK;
    }

    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_20",
                          "- SUCCESSFUL, status = %d", status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_20",
                          "- FAILED, status = %d",status));
    }

    return (status);

}



/*******************************************************************************
*
*  Function Name    : FFS_TestCase_21
*
*  Description      : Test to check Deleting the file which has closed
*                             [PRE CONDITION]     : NONE
*                             [POST CONDITION]    : NONE
*
*  Parameters       : [IN] ULONG testcase_id, gives test case id.
*
*  Changes          : None.
*
*  Returns          : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS FFS_TestCase_21(ULONG testcase_id)
{
    FFS_ERROR ffs_status;
    STATUS    status    = NOT_OK;
    ULONG     file_id;
    ULONG     file_size = SIZE_1KB;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "FFS_TestCase_21",
                      "Entry, testcase_id:[%u]", testcase_id));

    /*Creating a file  in Read & Write mode with file size 1KB*/
    ffs_status = APIFFS_Open("testfile21.bin", O_RDWR,
                                file_size, TRUE, &file_id, FFS_OPEN_FLAG);
    if(ffs_status == FFS_ERR_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_21",
                          "APIFFS_Open Successful"));

        /*Close file*/
        ffs_status = APIFFS_Close(file_id);
        if(ffs_status == FFS_ERR_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_21",
                              "APIFFS_Close- Successfull"));

            /*Delete file*/
            ffs_status = APIFFS_Delete("testfile21.bin");
            if(ffs_status == FFS_ERR_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_21",
                                  "APIFFS_Delete -Successful, ffs_status = [%d]", ffs_status));
                status = OK;
            }
            else
            {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_21",
                              "APIFFS_Delete FAILED, ffs_status = [%d]", ffs_status));
            }
        }
        else
        {
            /*Delete File*/
            APIFFS_Delete("testfile21.bin");
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_21",
                              "APIFFS_Close FAILED, APIFFS_Delete - deletes file, ffs_status = [%u]",ffs_status));
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_21",
                          "APIFFS_Open -FAILED, ffs_status = [%u]",ffs_status));
    }

    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_21",
                          "- SUCCESSFUL, status = %d", status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_21",
                          "- FAILED, status = %d", status));
    }

    return (status);
}



/*******************************************************************************
*
*  Function Name    : FFS_TestCase_22
*
*  Description      : Test to check File Information for Non existing file.
*                              [PRE CONDITION]     : NONE
*                              [POST CONDITION]    : NONE
*
*  Parameters       : [IN] ULONG testcase_id, gives test case id.
*
*  Changes          : None.
*
*  Returns          : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS FFS_TestCase_22(ULONG testcase_id)
{
    FFS_ERROR ffs_status;
    STATUS    status    = NOT_OK;
    ULONG     file_id;
    ULONG     file_size = SIZE_1KB;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "FFS_TestCase_22",
                      "Entry, testcase_id:[%u]", testcase_id));

    /*File Information - Non existing file*/
    ffs_status = APIFFS_GetFileInfo("testfile22.bin", &file_id, &file_size);
    if(ffs_status == FFS_ERR_FILE_NOT_FOUND)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase22",
                          "APIFFS_GetFileInfo returns FFS_ERR_FILE_NOT_FOUND which is expected behavior"));
        status = OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase22",
                          "Return type doesn't match FFS_ERR_FILE_NOT_FOUND, ffs_status = [%d]", ffs_status));
    }

    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_22",
                          "- SUCCESSFUL, status = %d", status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_22",
                          "- FAILED, status = %u", status));
    }

    return (status);

}



/*******************************************************************************
*
*  Function Name    : FFS_TestCase_23
*
*  Description      : Test to check File information with file name as NULL
*                              [PRE CONDITION]     : NONE
*                              [POST CONDITION]    : NONE
*
*  Parameters       : [IN] ULONG testcase_id, gives test case id.
*
*  Changes          : None.
*
*  Returns          : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS FFS_TestCase_23(ULONG testcase_id)
{
    FFS_ERROR ffs_status;
    STATUS    status    = NOT_OK;
    ULONG     file_id;
    ULONG     file_size = SIZE_1KB;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "FFS_TestCase_23",
                      "Entry, testcase_id:[%u]", testcase_id));
                      
    APIFFS_Delete("testfile23.bin");

    /*Creating a file  in Read & Write mode with file size 1KB*/
    ffs_status = APIFFS_Open("testfile23.bin", O_RDWR,
                                    file_size, TRUE, &file_id, FFS_OPEN_FLAG);
    if(ffs_status == FFS_ERR_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_23",
                          "APIFFS_Open Successful, file_id = %d", file_id));

        /*File Information with file name as NULL */
        ffs_status = APIFFS_GetFileInfo(NULL, &file_id, &file_size);
        if(ffs_status == FFS_ERR_PARAMETER)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_23",
                              "APIFFS_GetFileInfo returns FFS_ERR_PARAMETER which is expected behavior"));

            /*Close file*/
            ffs_status = APIFFS_Close(file_id);
            if(ffs_status == FFS_ERR_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_23",
                                  "APIFFS_Close -   Successful"));

                /*Delete file*/
                ffs_status = APIFFS_Delete("testfile23.bin");
                if(ffs_status == FFS_ERR_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_23",
                                      "APIFFS_Delete -  Successful"));
                    status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_23",
                                      "APIFFS_Delete - FAILED, ffs_status = [%d]", ffs_status));
                }
            }
            else
            {
                APIFFS_Delete("testfile23.bin");
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_23",
                                  "APIFFS_Close - FAILED, ffs_status = [%d]", ffs_status));
            }
        }
        else
        {
            /*Close File*/
            APIFFS_Close(file_id);
            /*Delete File*/
            APIFFS_Delete("testfile23.bin");
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_23",
                              "Return type doesn't match FFS_ERR_PARAMETER, ffs_status = [%d]", ffs_status));
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_23",
                          "APIFFS_Open FAILED, ffs_status = [%d]", ffs_status));
    }

    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_23",
                          "- SUCCESSFUL, status = %d", status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_23",
                          "- FAILED, status = %d", status));
    }

    return (status);

}



/*******************************************************************************
*
*  Function Name    : FFS_TestCase_24
*
*  Description      : Test to check File Size of the file
*                              [PRE CONDITION]     : NONE
*                              [POST CONDITION]    : NONE
*
*  Parameters       : [IN] ULONG testcase_id, gives test case id.
*
*  Changes          : None.
*
*  Returns          : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS FFS_TestCase_24(ULONG testcase_id)
{
    FFS_ERROR ffs_status;
    STATUS    status    = NOT_OK;
    ULONG     file_id;
    ULONG     file_size = SIZE_1KB;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "FFS_TestCase_24",
                      "Entry, testcase_id:[%u]", testcase_id));

    /*Creating a file  in Read & Write mode with file size 1KB*/
    ffs_status = APIFFS_Open("testfile24.bin", O_RDWR,
                                    file_size, TRUE, &file_id, FFS_OPEN_FLAG);
    if(ffs_status == FFS_ERR_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_24",
                          "APIFFS_Open Successful, file_id = %d", file_id));

        /*Get File size*/
        ffs_status = APIFFS_GetFileSize(file_id, &file_size);
        if(ffs_status == FFS_ERR_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_24",
                              "APIFFS_GetFileSize Successful, file_size = %u", file_size));

            /*Close file*/
            ffs_status = APIFFS_Close(file_id);
            if(ffs_status == FFS_ERR_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_24",
                                  "APIFFS_Close -   Successful"));

                /*Delete file*/
                ffs_status = APIFFS_Delete("testfile24.bin");
                if(ffs_status == FFS_ERR_OK)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_24",
                                      "APIFFS_Delete -  Successful"));
                    status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_24",
                                      "APIFFS_Delete - FAILED, ffs_status = [%d]", ffs_status));
                }
            }
            else
            {
                /*Delete file*/
                APIFFS_Delete("testfile24.bin");
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_24",
                                  "APIFFS_Close - FAILED, ffs_status = [%d]", ffs_status));
            }
        }
        else
        {
            /*Close file*/
            APIFFS_Close(file_id);
            /*Delete File*/
            APIFFS_Delete("testfile24.bin");
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_24",
                              "APIFFS_GetFileSize FAILED, ffs_status = [%d]", ffs_status));
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_24",
                          "APIFFS_Open FAILED, ffs_status = [%d]", ffs_status));
    }

    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_24",
                          "- SUCCESSFUL, status = %d", status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_24",
                          "- FAILED, status = %d", status));
    }

    return (status);

}



/*******************************************************************************
*
*  Function Name    : FFS_TestCase_25
*
*  Description      : Test to check the File Size for Non existing file.
*                              [PRE CONDITION]     : NONE
*                              [POST CONDITION]    : NONE
*
*  Parameters       : [IN] ULONG testcase_id, gives test case id.
*
*  Changes          : None.
*
*  Returns          : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS FFS_TestCase_25(ULONG testcase_id)
{
    FFS_ERROR ffs_status;
    STATUS    status    = NOT_OK;
    ULONG     file_id;
    ULONG     file_size = SIZE_1KB;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "FFS_TestCase_25",
                      "Entry, testcase_id:[%u]", testcase_id));

    /*Creating a file  in Read & Write mode with file size 1KB*/
    ffs_status = APIFFS_Open("testfile25.bin", O_RDWR,
                                    file_size, TRUE, &file_id, FFS_OPEN_FLAG);
    if(ffs_status == FFS_ERR_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_25",
                          "APIFFS_Open Successful, file_id = %d", file_id));

        /*Close file*/
        ffs_status = APIFFS_Close(file_id);
        if(ffs_status == FFS_ERR_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_25",
                              "APIFFS_Close- Successfull"));

            /*Delete file*/
            ffs_status = APIFFS_Delete("testfile25.bin");
            if(ffs_status == FFS_ERR_OK)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_25",
                                  "APIFFS_Delete -  Successful"));

                /*Get file-size to the non existent file*/
                ffs_status = APIFFS_GetFileSize(file_id, &file_size);
                if(ffs_status == FFS_ERR_FILE_NOT_FOUND)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_25",
                                      "APIFFS_GetFileSize return FFS_ERR_FILE_NOT_FOUND which is expected behavior"));
                    status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_25",
                                      "Return type doesn't match FFS_ERR_FILE_NOT_FOUND, ffs_status = [%d]", ffs_status));
                }
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_25",
                                  "APIFFS_Delete - FAILED, ffs_status = [%d]", ffs_status));
            }
        }
        else
        {
            /*Delete File*/
            APIFFS_Delete("testfile25.bin");
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_25",
                              "APIFFS_Close - FAILED, ffs_status = [%d]", ffs_status));
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_25",
                          "APIFFS_Open FAILED, ffs_status = [%d]", ffs_status));
    }

    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_25",
                          "- SUCCESSFUL, status = %d", status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_25",
                          "- FAILED, status = %d", status));
    }

    return (status);

}



/*******************************************************************************
*
*  Function Name    : FFS_TestCase_26
*
*  Description      : Test to check File Close - After delete.
*                              [PRE CONDITION]     : NONE
*                              [POST CONDITION]    : NONE
*
*  Parameters       : [IN] ULONG testcase_id, gives test case id.
*
*  Changes          : None.
*
*  Returns          : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS FFS_TestCase_26(ULONG testcase_id)
{
    FFS_ERROR ffs_status;
    STATUS    status    = NOT_OK;
    ULONG     file_id;
    ULONG     file_size = SIZE_1KB;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "FFS_TestCase_26",
                      "Entry, testcase_id:[%u]", testcase_id));

    /*Creating a file  in Read & Write mode with file size 1KB*/
    ffs_status = APIFFS_Open("testfile26.bin", O_RDWR,
                                    file_size, TRUE, &file_id, FFS_OPEN_FLAG);
    if(ffs_status == FFS_ERR_OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_26",
                          "APIFFS_Open Successful"));

        /*Delete file*/
        ffs_status = APIFFS_Delete("testfile26.bin");
        if(ffs_status == FFS_ERR_OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_26",
                              "APIFFS_Delete - Successful"));

            /*Close the non existent file*/
            ffs_status = APIFFS_Close(file_id);
            if(ffs_status == FFS_ERR_FILE_NOT_FOUND)
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_26",
                                  "APIFFS_Close return FFS_ERR_FILE_NOT_FOUND which is expected behavior"));
                status = OK;
            }
            else
            {
                /*Delete File*/
                APIFFS_Delete("testfile26.bin");
                DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_26",
                                  "return type doesn't match FFS_ERR_FILE_NOT_FOUND, ffs_status = [%d]", ffs_status));
            }
        }

        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_26",
                              "APIFFS_Delete - FAILED, ffs_status = [%d]", ffs_status));
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_26",
                          "APIFFS_Open FAILED, ffs_status = [%d]", ffs_status));
    }

    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_26",
                          "- SUCCESSFUL, status = %d",status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_26",
                          "- FAILED, status = %d", status));
    }

    return (status);
}



/*******************************************************************************
*
*  Function Name    : FFS_TestCase_27
*
*  Description      : Test to check Create a file with File Name exceeds 255 characters.
*                              [PRE CONDITION]     : NONE
*                              [POST CONDITION]    : NONE
*
*  Parameters       : [IN] ULONG testcase_id, gives test case id.
*
*  Changes          : None.
*
*  Returns          : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS FFS_TestCase_27(ULONG testcase_id)
{
    FFS_ERROR ffs_status;
    STATUS    status    	= NOT_OK;
    ULONG     file_id;
    ULONG     file_size 	= SIZE_1KB;
    UBYTE 		file_name[]	= "BBBBBBBBBBBttttttttttttttttttttttttttttttttBBBBBBBBBBBBBBBBBBBBBBBBBBBBAAAAAAAAAAAAAAAAAAAAA!!!!!!!!!!!!!!!!!!!!***************)))))*)*)*)*))*********************)**********)************************************************************************************************%%%%";

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "FFS_TestCase_27",
                        "Entry, testcase_id:[%u]", testcase_id));

    /*Creating a file with file-name exceeds 255 characters in Read & Write mode*/
    ffs_status = APIFFS_Open(file_name, O_RDWR,
                                file_size, TRUE, &file_id, FFS_OPEN_FLAG);

    if(ffs_status == FFS_ERR_PARAMETER)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "FFS_TestCase_27",
                          "APIFFS_Open returns FFS_ERR_PARAMETER which is expected behavior"));
        status =OK;

    }
    else
    {
        /*Close file*/
        APIFFS_Close(file_id);
        /*Delete File*/
        APIFFS_Delete("testfile27.bin");
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_27",
                          "return type doesn't match FFS_ERR_PARAMETER, ffs_status = %d", ffs_status));
    }

    if(status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_27",
                          "- SUCCESSFUL, status = %d", status));
    }
    else
    {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "FFS_TestCase_27",
                          "- FAILED, status = %d", status));
    }

    return (status);

}

