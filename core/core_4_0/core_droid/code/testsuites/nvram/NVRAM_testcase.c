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
*  Project Name      :   DROID
*  Task/Module Name  :   NVRAM
*  File Name         :   NVRAM_TestCase.c
*  Author            :   Manjunath B
*  Originated        :   12/10/2010
*  Description       :   NVRAM TestCases
*
**************************************************************************/

/* ANSI includes */
#include <stdio.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apinvram.h"
#include "apixdbg.h"
#include "api_cmm.h"
#include "apisvm.h"

/* Intermodule includes */
#include "coredbg.h"

/* Intramodule includes */
#include "suite_nvram.h"


#define  INVALID_RANGE      (50)          /* Invalid enum value */
#define  SIZE_10B           (10)          /* Size 10 bytes */
#define  SIZE_20B           (20)          /* Size 20 bytes */
#define  SIZE_30B           (30)          /* Size 30 bytes */
#define  SIZE_40B           (40)          /* Size 40 bytes */
#define  SIZE_1MB           (1024*1024)   /* Size 1MB */
#define  INPUT_DATA         (200)         /* To write the data */



/*******************************************************************************
*
*  Function Name   : Droid_APIRequestNVRAM
*
*  Description     :
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN]NVRAM_AREA_TYPE nvram_area_type, indicates NVRAM area
*                    [IN]USHORT          number_bytes,    reserves number of bytes
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS Droid_APIRequestNVRAM(NVRAM_AREA_TYPE nvram_area_type, USHORT number_bytes)
{
    STATUS status;
    status = APIRequestNVRAMEx(nvram_area_type, number_bytes);
    if(OK == status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Droid_APIRequestNVRAM",
                         "APIRequestNVRAM returns OK, status=[%d]\n", status));
    }
    else
    if(ILLEGAL_PARAMETER == status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Droid_APIRequestNVRAM",
                         "APIRequestNVRAM returns ILLEGAL_PARAMETER, status=[%d]\n", status));
    }
    else
    if(ERROR == status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Droid_APIRequestNVRAM",
                         "APIRequestNVRAM returns ERROR, status=[%d]\n", status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Droid_APIRequestNVRAM",
                         "APIRequestNVRAM FAILED, status=[%d]\n", status));
    }

    return(status);
}


/*******************************************************************************
*
*  Function Name   : NVRAM_TestCase_1
*
*  Description     : Test to check the read and write operation in NVRAM
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives NVRAM test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS NVRAM_TestCase_1(ULONG testcase_id)
{
    STATUS  status              =   NOT_OK;
    STATUS  nvram_status        =   NOT_OK;
    UBYTE   *write_buffer       =   NULL;
    UBYTE   *read_buffer        =   NULL;
    UBYTE   input_data          =   0;
    USHORT  count               =   0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_1",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /* Request NVRAM size */
    status = Droid_APIRequestNVRAM(AREA_RESERVED_1, SIZE_40B);
    if(status == OK)
    {
        write_buffer = (UBYTE*)APIMalloc(SIZE_10B);
        if(write_buffer != NULL)
        {
            for(count = 0; count < SIZE_10B; count++)
            {
                write_buffer[count] = input_data++;
            }

            /* Write data into the NVRAM */
            status = APIWriteNVRAMEx(AREA_RESERVED_1, 0, SIZE_10B, write_buffer);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_1",
                             "APIWriteNVRAM returns the status=[%d]\n", status));
            if(status == OK)
            {
                /* Read the written data from NVRAM */
                read_buffer = (UBYTE*)APIMalloc(SIZE_10B);
                if(read_buffer != NULL)
                {
                    status = APIReadNVRAMEx(AREA_RESERVED_1, 0, SIZE_10B, read_buffer);
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_1",
                                     "APIReadNVRAM returns the status=[%d]\n", status));
                    if(status == OK)
                    {
                        /* Compare tha read data with written data */
                        for(count = 0; count < SIZE_10B; count++)
                        {
                            if(write_buffer[count] != read_buffer[count])
                            {
                                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_1",
                                                 "FAILED: Read buffer & write buffer values doesn't match"));
                                nvram_status = NOT_OK;
                                break;
                            }
                            else
                            {
                                nvram_status = OK;
                            }
                        }
                    }
                    /* Deallocate read_buffer */
                    APIFree(read_buffer);
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_1",
                                     "APIMalloc [read_buffer]- FAILED\n"));
                }
            }
            /* Deallocate write_buffer */
            APIFree(write_buffer);
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_1",
                             "APIMalloc [write_buffer]- FAILED\n"));
        }
    }

    if(OK == nvram_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_1",
                         "TESTCASE PASSED, status=[%d]\n", nvram_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_1",
                         "TESTCASE FAILED, status=[%d]\n", nvram_status));
    }

    return(nvram_status);
}



/*******************************************************************************
*
*  Function Name   : NVRAM_TestCase_2
*
*  Description     : Test to request the size with invalid area type.
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives NVRAM test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS NVRAM_TestCase_2(ULONG testcase_id)
{
    STATUS status       = NOT_OK;
    STATUS nvram_status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_2",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /* Request the NVRAM area by giving invalid area type */
    status = Droid_APIRequestNVRAM(INVALID_RANGE, SIZE_40B);
    nvram_status = ((status == ILLEGAL_PARAMETER) ? OK : NOT_OK);
    if(OK == nvram_status)
    {
        /* Request NVRAM area with area_type = 0 */
        status = Droid_APIRequestNVRAM(0, SIZE_40B);
        nvram_status = ((status == ILLEGAL_PARAMETER) ? OK : NOT_OK);
    }

    if(OK == nvram_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_2",
                         "TESTCASE PASSED, status=[%d]\n", nvram_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_2",
                         "TESTCASE FAILED, status=[%d]\n", nvram_status));
    }

    return(nvram_status);
}



/*******************************************************************************
*
*  Function Name   : NVRAM_TestCase_3
*
*  Description     : Test to request the size with number of bytes as NULL.
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives NVRAM test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS NVRAM_TestCase_3(ULONG testcase_id)
{
    STATUS status       = NOT_OK;
    STATUS nvram_status = NOT_OK;

    /* Request NVRAM area with number_bytes as NULL */
    status = APIRequestNVRAM(EMAIL_AREA_NVRAM, NULL);
    nvram_status = ((status == ILLEGAL_PARAMETER) ? OK : NOT_OK);

    if(OK == nvram_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_3",
                         "TESTCASE PASSED, status=[%d]\n", nvram_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_3",
                         "TESTCASE FAILED, status=[%d]\n", nvram_status));
    }

    return(nvram_status);
}



/*******************************************************************************
*
*  Function Name   : NVRAM_TestCase_4
*
*  Description     : Test to write the data into NVRAM with invalid area_type.
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives NVRAM test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS NVRAM_TestCase_4(ULONG testcase_id)
{
    STATUS  status          =   NOT_OK;
    STATUS  nvram_status    =   NOT_OK;
    USHORT  count           =   0;
    UBYTE   *write_buffer   =   NULL;
    UBYTE   input_data      =   0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_4",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /* Request NVRAM area size */
    status = Droid_APIRequestNVRAM(AREA_RESERVED_1, SIZE_40B);
    if(OK == status)
    {
        write_buffer = (UBYTE*)APIMalloc(SIZE_10B);
        if(write_buffer != NULL)
        {
            for(count = 0; count < SIZE_10B; count++)
            {
                write_buffer[count] = input_data++;
            }

            /* write data to NVRAM with invalid area_type */
            status = APIWriteNVRAMEx(INVALID_RANGE, SIZE_10B, SIZE_10B, write_buffer);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_4",
                             "APIWriteNVRAM returns the status=[%d]\n", status));
            nvram_status = ((status == ILLEGAL_PARAMETER) ? OK : NOT_OK);
            APIFree(write_buffer);
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_4",
                             "APIMalloc - FAILED\n"));
        }
    }

    if(OK == nvram_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_4",
                         "TESTCASE PASSED, status=[%d]\n", nvram_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_4",
                         "TESTCASE FAILED, status=[%d]\n", nvram_status));
    }

    return(nvram_status);
}



/*******************************************************************************
*
*  Function Name   : NVRAM_TestCase_5
*
*  Description     : Test to write the data into NVRAM with addr as NULL
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives NVRAM test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS NVRAM_TestCase_5(ULONG testcase_id)
{
    STATUS  status          =   NOT_OK;
    STATUS  nvram_status    =   NOT_OK;
    UBYTE   *write_buffer   =   NULL;
    UBYTE   input_data      =   0;
    USHORT  count           =   0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_5",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /* Request NVRAM area size */
    status = Droid_APIRequestNVRAM(AREA_RESERVED_1, SIZE_40B);
    if(OK == status)
    {
        write_buffer = (UBYTE*)APIMalloc(SIZE_10B);
        if(write_buffer != NULL)
        {
            for(count = 0; count < SIZE_10B; count++)
            {
                write_buffer[count] = input_data++;
            }

            /* write data to NVRAM with addr as NULL */
            status = APIWriteNVRAMEx(AREA_RESERVED_1, NULL, SIZE_10B, write_buffer);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_5",
                             "APIWriteNVRAM returns the status=[%d]\n", status));

            nvram_status = ((status == OK) ? OK : NOT_OK);
            APIFree(write_buffer);
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_5",
                             "APIMalloc - FAILED\n"));
        }
    }

    if(OK == nvram_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_5",
                         "TESTCASE PASSED, status=[%d]\n", nvram_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_5",
                         "TESTCASE FAILED, status=[%d]\n", nvram_status));
    }

    return(nvram_status);
}



/*******************************************************************************
*
*  Function Name   : NVRAM_TestCase_6
*
*  Description     : Test to write the data into NVRAM with data_length as NULL
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives NVRAM test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS NVRAM_TestCase_6(ULONG testcase_id)
{
    STATUS  status          =   OK;
    STATUS  nvram_status    =   NOT_OK;
    UBYTE   *write_buffer   =   NULL;
    UBYTE   input_data      =   0;
    USHORT  count           =   0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_6",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /* Request NVRAM area size */
    status = Droid_APIRequestNVRAM(AREA_RESERVED_1, SIZE_40B);
    if(OK == status)
    {
        write_buffer = (UBYTE*)APIMalloc(SIZE_10B);
        if(write_buffer != NULL)
        {
            for(count = 0; count < SIZE_10B; count++)
            {
                write_buffer[count] = input_data++;
            }

            /* write data to NVRAM with data_length as NULL */
            status = APIWriteNVRAMEx(AREA_RESERVED_1, 0, NULL, write_buffer);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_6",
                             "APIWriteNVRAM returns the status=[%d]\n", status));

            nvram_status = ((status == NOT_OK) ? OK : NOT_OK);
            APIFree(write_buffer);
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_6",
                             "APIMalloc - FAILED\n"));
        }
    }

    if(OK == nvram_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_6",
                         "TESTCASE PASSED, status=[%d]\n", nvram_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_6",
                         "TESTCASE FAILED, status=[%d]\n", nvram_status));
    }

    return(nvram_status);
}



/*******************************************************************************
*
*  Function Name   : NVRAM_TestCase_7
*
*  Description     : Test to write the data with data_addr as NULL
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives NVRAM test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS NVRAM_TestCase_7(ULONG testcase_id)
{
    STATUS  status          =   OK;
    STATUS  nvram_status    =   NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_7",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /* Request NVRAM area size */
    status = Droid_APIRequestNVRAM(AREA_RESERVED_1, SIZE_40B);
    if(OK == status)
    {
        /* Write data to NVRAM with data_addr as NULL */
        status = APIWriteNVRAMEx(AREA_RESERVED_1, 0, SIZE_10B, NULL);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_7",
                         "APIWriteNVRAM returns the status=[%d]\n", status));

        nvram_status = ((status == ILLEGAL_PARAMETER) ? OK : NOT_OK);
    }

    if(nvram_status == OK)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_7",
                         "TESTCASE PASSED, status=[%d]\n", nvram_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_7",
                         "TESTCASE FAILED, status=[%d]\n", nvram_status));
    }

    return(nvram_status);
}



/*******************************************************************************
*
*  Function Name   : NVRAM_TestCase_8
*
*  Description     : Test to write the data with addr+data_length lies outside
*                    the reserved area.
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives NVRAM test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS NVRAM_TestCase_8(ULONG testcase_id)
{
    STATUS  status          =   OK;
    STATUS  nvram_status    =   NOT_OK;
    UBYTE   *write_buffer   =   NULL;
    UBYTE   input_data      =   0;
    USHORT  count           =   0;
    UBYTE   addr            =   100; /* Adress begins from 100 */

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_8",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /* Request NVRAM area size */
    status = Droid_APIRequestNVRAM(AREA_RESERVED_1, SIZE_40B);
    if(OK == status)
    {
        /* Allocate 4KB to write_buffer */
        write_buffer = (UBYTE*)APIMalloc(SIZE_40B);
        if(write_buffer != NULL)
        {
            for(count = 0; count < SIZE_40B; count++)
            {
                write_buffer[count] = input_data++;
            }

            /* write the data with addr+data_length lies outside the reserved area */
            status = APIWriteNVRAMEx(AREA_RESERVED_1, addr, SIZE_40B, write_buffer);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_8",
                             "APIWriteNVRAM returns the status=[%d]\n", status));

            nvram_status = ((status == ILLEGAL_PARAMETER) ? OK : NOT_OK);
            /* De-allocate write_buffer */
            APIFree(write_buffer);
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_8",
                             "APIMalloc - FAILED\n"));
        }
    }

    if(OK == nvram_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_8",
                         "TESTCASE PASSED, status=[%d]\n", nvram_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_8",
                         "TESTCASE FAILED, status=[%d]\n", nvram_status));
    }

    return(nvram_status);
}



/*******************************************************************************
*
*  Function Name   : NVRAM_TestCase_9
*
*  Description     : Test to read the data from NVRAM with invalid area_type.
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives NVRAM test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS NVRAM_TestCase_9(ULONG testcase_id)
{
    STATUS  status          =   OK;
    STATUS  nvram_status    =   NOT_OK;
    UBYTE   *write_buffer   =   NULL;
    UBYTE   *read_buffer    =   NULL;
    UBYTE   input_data      =   0;
    USHORT  count           =   0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_9",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /* Request 1KB from AREA_RESERVED_2 area */
    status = Droid_APIRequestNVRAM(AREA_RESERVED_2, SIZE_10B);
    if(OK == status)
    {
        write_buffer = (UBYTE*)APIMalloc(SIZE_10B);
        if(write_buffer != NULL)
        {
            for(count = 0; count < SIZE_10B; count++)
            {
                write_buffer[count] = input_data++;
            }

            /* Write data to AREA_RESERVED_2 area */
            status = APIWriteNVRAMEx(AREA_RESERVED_2, 0, SIZE_10B, write_buffer);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_9",
                             "APIWriteNVRAM returns the status=[%d]\n", status));
            if(OK == status)
            {
                read_buffer = (UBYTE*)APIMalloc(SIZE_10B);
                if(read_buffer != NULL)
                {
                    /* Read the written data with invalid area_type */
                    status = APIReadNVRAMEx(INVALID_RANGE, 0, SIZE_10B, read_buffer);
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_9",
                                     "APIReadNVRAM returns the status=[%d]\n", status));

                    nvram_status = ((status == ILLEGAL_PARAMETER) ? OK : NOT_OK);
                    APIFree(read_buffer);
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_9",
                                     "read_buffer - APIMalloc - FAILED\n"));
                }
            }
            APIFree(write_buffer);
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_9",
                             "write_buffer - APIMalloc - FAILED\n"));
        }
    }

    if(OK == nvram_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_9",
                         "TESTCASE PASSED, status=[%d]\n", nvram_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_9",
                         "TESTCASE FAILED, status=[%d]\n", nvram_status));
    }

    return(nvram_status);
}



/*******************************************************************************
*
*  Function Name   : NVRAM_TestCase_10
*
*  Description     : Test to read the data from NVRAM with addr as NULL
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives NVRAM test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS NVRAM_TestCase_10(ULONG testcase_id)
{
    STATUS  status          =   OK;
    STATUS  nvram_status    =   NOT_OK;
    UBYTE   *write_buffer   =   NULL;
    UBYTE   *read_buffer    =   NULL;
    UBYTE   input_data      =   0;
    USHORT  count           =   0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_10",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /* Request 1KB from AREA_RESERVED_2 area */
    status = Droid_APIRequestNVRAM(AREA_RESERVED_2, SIZE_10B);
    if(OK == status)
    {
        write_buffer = (UBYTE*)APIMalloc(SIZE_10B);
        if(write_buffer != NULL)
        {
            for(count = 0; count < SIZE_10B; count++)
            {
                write_buffer[count] = input_data++;
            }

            /* Write data to AREA_RESERVED_2 */
            status = APIWriteNVRAMEx(AREA_RESERVED_2, 0, SIZE_10B, write_buffer);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_10",
                             "APIWriteNVRAM returns the status=[%d]\n", status));
            if(OK == status)
            {
                read_buffer = (UBYTE*)APIMalloc(SIZE_10B);
                if(read_buffer != NULL)
                {
                    /* Read the written area with addr as NULL */
                    status = APIReadNVRAMEx(AREA_RESERVED_2, NULL, SIZE_10B, read_buffer);
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_10",
                                     "APIReadNVRAM returns the status=[%d]\n", status));

                    nvram_status = ((status == OK) ? OK : NOT_OK);
                    APIFree(read_buffer);
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_10",
                                     "read_buffer - APIMalloc - FAILED\n"));
                }
            }
            APIFree(write_buffer);
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_10",
                             "write_buffer - APIMalloc - FAILED\n"));
        }
    }

    if(OK == nvram_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_10",
                         "TESTCASE PASSED, status=[%d]\n", nvram_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_10",
                         "TESTCASE FAILED, status=[%d]\n", nvram_status));
    }

    return(nvram_status);
}



/*******************************************************************************
*
*  Function Name   : NVRAM_TestCase_11
*
*  Description     : Test to read the data from NVRAM with data_length as NULL
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives NVRAM test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS NVRAM_TestCase_11(ULONG testcase_id)
{
    STATUS  status          =   NOT_OK;
    STATUS  nvram_status    =   NOT_OK;
    UBYTE   *write_buffer   =   NULL;
    UBYTE   *read_buffer    =   NULL;
    UBYTE   input_data      =   0;
    USHORT  count           =   0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_11",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /* Request 1KB from AREA_RESERVED_2 area */
    status = Droid_APIRequestNVRAM(AREA_RESERVED_2, SIZE_10B);
    if(OK == status)
    {
        write_buffer = (UBYTE*)APIMalloc(SIZE_10B);
        if(write_buffer != NULL)
        {
            for(count = 0; count < SIZE_10B; count++)
            {
                write_buffer[count] = input_data++;
            }

            /* Write data to AREA_RESERVED_2 */
            status = APIWriteNVRAMEx(AREA_RESERVED_2, 0, SIZE_10B, write_buffer);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_11",
                             "APIWriteNVRAM returns the status=[%d]\n", status));
            if(OK == status)
            {
                read_buffer = (UBYTE*)APIMalloc(SIZE_10B);
                if(read_buffer != NULL)
                {
                    /* Read the written data with data_length as NULL */
                    status = APIReadNVRAMEx(AREA_RESERVED_2, 0, NULL, read_buffer);
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_11",
                                     "APIReadNVRAM returns the status=[%d]\n", status));

                    nvram_status = ((status == OK) ? OK : NOT_OK);
                    APIFree(read_buffer);
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_11",
                                     "read_buffer - APIMalloc - FAILED\n"));
                }
            }
            APIFree(write_buffer);
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_11",
                             "write_buffer - APIMalloc - FAILED\n"));
        }
    }

    if(OK == nvram_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_11",
                         "TESTCASE PASSED, status=[%d]\n", nvram_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_11",
                         "TESTCASE FAILED, status=[%d]\n", nvram_status));
    }

    return(nvram_status);
}



/*******************************************************************************
*
*  Function Name   : NVRAM_TestCase_12
*
*  Description     : Test to read the data from NVRAM with data_addr as NULL
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives NVRAM test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS NVRAM_TestCase_12(ULONG testcase_id)
{
    STATUS  status          =   NOT_OK;
    STATUS  nvram_status    =   NOT_OK;
    UBYTE   *write_buffer   =   NULL;
    UBYTE   input_data      =   0;
    USHORT  count           =   0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_12",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /* Request 1KB from AREA_RESERVED_2 area */
    status = Droid_APIRequestNVRAM(AREA_RESERVED_2, SIZE_10B);
    if(OK == status)
    {
        write_buffer = (UBYTE*)APIMalloc(SIZE_10B);
        if(write_buffer != NULL)
        {
            for(count = 0; count < SIZE_10B; count++)
            {
                write_buffer[count] = input_data++;
            }

            /* Write data to AREA_RESERVED_2 */
            status = APIWriteNVRAMEx(AREA_RESERVED_2, 0, SIZE_10B, write_buffer);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_12",
                             "APIWriteNVRAM returns the status=[%d]\n", status));
            if(OK == status)
            {
                /* Read the written data with data_addr as NULL */
                status = APIReadNVRAMEx(AREA_RESERVED_2, 0, SIZE_10B, NULL);
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_12",
                                 "APIReadNVRAM returns the status=[%d]\n", status));

                nvram_status = ((status == ILLEGAL_PARAMETER) ? OK : NOT_OK);
            }
            APIFree(write_buffer);
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_12",
                             "write_buffer - APIMalloc - FAILED\n"));
        }
    }

    if(OK == nvram_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_12",
                         "TESTCASE PASSED, status=[%d]\n", nvram_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_12",
                         "TESTCASE FAILED, status=[%d]\n", nvram_status));
    }

    return(nvram_status);
}



/*******************************************************************************
*
*  Function Name   : NVRAM_TestCase_13
*
*  Description     : Test to read the data with addr+data_length lies outside
*                    the reserved area.
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives NVRAM test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS NVRAM_TestCase_13(ULONG testcase_id)
{
    STATUS  status          =   NOT_OK;
    STATUS  nvram_status    =   NOT_OK;
    UBYTE   *write_buffer   =   NULL;
    UBYTE   *read_buffer    =   NULL;
    UBYTE   input_data      =   0;
    USHORT  count           =   0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_13",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /* Request 1KB from AREA_RESERVED_2 area */
    status = Droid_APIRequestNVRAM(AREA_RESERVED_2, SIZE_10B);
    if(OK == status)
    {
        write_buffer = (UBYTE*)APIMalloc(SIZE_10B);
        if(write_buffer != NULL)
        {
            for(count = 0; count < SIZE_10B; count++)
            {
                write_buffer[count] = input_data++;
            }

            /* Write data to AREA_RESERVED_2 */
            status = APIWriteNVRAMEx(AREA_RESERVED_2, 0, SIZE_10B, write_buffer);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_13",
                             "APIWriteNVRAM returns the status=[%d]\n", status));
            if(OK == status)
            {
                read_buffer = (UBYTE*)APIMalloc(SIZE_10B);
                if(read_buffer != NULL)
                {
                    /* Read the data with addr and data_length lies outside the reserved area */
                    status = APIReadNVRAMEx(AREA_RESERVED_2, 0, SIZE_10B+1, read_buffer);
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_13",
                                     "APIReadNVRAM returns the status=[%d]\n", status));

                    nvram_status = ((status == ERROR) ? OK : NOT_OK);
                    APIFree(read_buffer);
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_13",
                                     "read_buffer - APIMalloc - FAILED\n"));
                }
            }
            APIFree(write_buffer);
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_13",
                             "write_buffer - APIMalloc - FAILED\n"));
        }
    }

    if(OK == nvram_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_13",
                         "TESTCASE PASSED, status=[%d]\n", nvram_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_13",
                         "TESTCASE FAILED, status=[%d]\n", nvram_status));
    }

    return(nvram_status);
}



/*******************************************************************************
*
*  Function Name   : NVRAM_TestCase_14
*
*  Description     : Test to read the written data from invalid address
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives NVRAM test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS NVRAM_TestCase_14(ULONG testcase_id)
{
    STATUS  status          =   NOT_OK;
    STATUS  nvram_status    =   NOT_OK;
    UBYTE   *write_buffer   =   NULL;
    UBYTE   *read_buffer    =   NULL;
    UBYTE   input_data      =   0;
    USHORT  count           =   0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_14",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /* Request 4KB from AREA_RESERVED_3 NVRAM area*/
    status = Droid_APIRequestNVRAM(AREA_RESERVED_3, SIZE_20B);
    if(OK == status)
    {
        write_buffer = (UBYTE*)APIMalloc(SIZE_10B);
        if(write_buffer != NULL)
        {
            for(count = 0; count < SIZE_10B; count++)
            {
                write_buffer[count] = input_data++;
            }

            /* Write 1KB of data to AREA_RESERVED_3 */
            status = APIWriteNVRAMEx(AREA_RESERVED_3, 0, SIZE_10B, write_buffer);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_14",
                             "APIWriteNVRAM returns the status=[%d]\n", status));
            if(OK == status)
            {
                read_buffer = (UBYTE*)APIMalloc(SIZE_10B);
                if(read_buffer != NULL)
                {
                    /* Read the data from invalid address */
                    status == APIReadNVRAMEx(AREA_RESERVED_3, 10, SIZE_10B, read_buffer);
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_14",
                                     "APIReadNVRAM returns the status=[%d]\n", status));
                    if(OK == status)
                    {
                        for(count = 0; count < SIZE_10B; count++)
                        {
                            nvram_status = ((write_buffer[count] != read_buffer[count]) ? OK : NOT_OK);
                            break;
                        }
                    }
                    APIFree(read_buffer);
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_14",
                                     "read_buffer - APIMalloc - FAILED\n"));
                }
            }
            APIFree(write_buffer);
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_14",
                             "write_buffer - APIMalloc - FAILED\n"));
        }
    }

    if(OK == nvram_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_14",
                         "TESTCASE PASSED, status=[%d]\n", nvram_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_14",
                         "TESTCASE FAILED, status=[%d]\n", nvram_status));
    }

    return(nvram_status);
}



/*******************************************************************************
*
*  Function Name   : NVRAM_TestCase_15
*
*  Description     : Test to get size for all area_types.
*
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives NVRAM test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS NVRAM_TestCase_15(ULONG testcase_id)
{
    STATUS          status          =   NOT_OK;
    STATUS          nvram_status    =   NOT_OK;
    ULONG           size            =   0;
    NVRAM_AREA_TYPE area_type;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_15",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    for(area_type = CA_AREA_NVRAM; area_type < MAX_NVRAM_AREA_TYPE; area_type++)
    {
        /* Request the size for all area types */
        status = APIGetNVRAMSizeEx(area_type, &size);
        if(status == OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_15",
                             "APIGetNVRAMSizeEx returns OK, area_type=[%u], size=[%u]\n", area_type, size));
            if(size != 0)
                nvram_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_15",
                             "APIGetNVRAMSizeEx FAILED, status=[%u]\n", status));
        }
    }

    if(OK == nvram_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_15",
                         "TESTCASE PASSED, status=[%d]\n", nvram_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_15",
                         "TESTCASE FAILED, status=[%d]\n", nvram_status));
    }

    return(nvram_status);
}



/*******************************************************************************
*
*  Function Name   : NVRAM_TestCase_16
*
*  Description     : Test to get NVRAM area size with invalid area_type
*
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives NVRAM test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS NVRAM_TestCase_16(ULONG testcase_id)
{
    STATUS          status          =   NOT_OK;
    STATUS          nvram_status    =   NOT_OK;
    ULONG           size            =   0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_16",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /* Get NVRAM area size by giving invalid area_type */
    status = APIGetNVRAMSizeEx(INVALID_RANGE, &size);
    if(NOT_OK == status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_16",
                         "APIGetNVRAMSizeEx returns NOT_OK, size=[%u], status=[%u]\n", size, status));
        nvram_status = OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_16",
                         "APIGetNVRAMSizeEx FAILED, status=[%u]\n", status));
    }

    if(OK == nvram_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_16",
                         "TESTCASE PASSED, status=[%d]\n", nvram_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_16",
                         "TESTCASE FAILED, status=[%d]\n", nvram_status));
    }

    return(nvram_status);
}



/*******************************************************************************
*
*  Function Name   : NVRAM_TestCase_17
*
*  Description     : Test to get NVRAM area size with o/p parameter as NULL
*
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives NVRAM test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS NVRAM_TestCase_17(ULONG testcase_id)
{
    STATUS          status          =   NOT_OK;
    STATUS          nvram_status    =   NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_17",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /* Get NVRAM area size with output parameter size as NULL */
    status = APIGetNVRAMSizeEx(AREA_RESERVED_2, NULL);
    if(NOT_OK == status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_17",
                         "APIGetNVRAMSizeEx returns NOT_OK, status=[%u]\n", status));
        nvram_status = OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_17",
                         "APIGetNVRAMSizeEx FAILED, status=[%u]\n", status));
    }

    if(OK == nvram_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_17",
                         "TESTCASE PASSED, status=[%d]\n", nvram_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_17",
                         "TESTCASE FAILED, status=[%d]\n", nvram_status));
    }

    return(nvram_status);
}



/*******************************************************************************
*
*  Function Name   : NVRAM_TestCase_18
*
*  Description     : Test to Resize the NVRAM area with valid parameters
*
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives NVRAM test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS NVRAM_TestCase_18(ULONG testcase_id)
{
    STATUS      status          =   NOT_OK;
    STATUS      nvram_status    =   NOT_OK;
    ULONG       size            =   0;
    USHORT      count           =   0;
    USHORT      loop_count      =   4; /* For loop limit */

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_18",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /* Request 4KB from the AREA_RESERVED_3 */
    status = Droid_APIRequestNVRAM(AREA_RESERVED_3, SIZE_20B);
    if(OK == status)
    {
        /* Get current size from the NVRAM area AREA_RESERVED_3 */
        status = APIGetNVRAMSizeEx(AREA_RESERVED_3, &size);
        if(OK == status)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_18",
                             "APIGetNVRAMSizeEx returns OK, size=[%u]\n", size));
            for(count = 1; count < loop_count; count++)
            {
                /* Resize the area - AREA_RESERVED_3 */
                status = APIResizeNVRAMEx(AREA_RESERVED_3, SIZE_10B*count);
                if(status == OK)
                {
                    /* Get the size of the area after resize */
                    status = APIGetNVRAMSizeEx(AREA_RESERVED_3, &size);
                    if(status == OK)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_18",
                                         "APIGetNVRAMSizeEx returns OK, size=[%u]\n", size));
                        if((SIZE_10B * count) == size)
                        {
                            nvram_status = OK;
                        }
                        else
                        {
                            nvram_status = NOT_OK;
                            break;
                        }
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_18",
                                         "APIGetNVRAMSizeEx (After resize) FAILED, status=[%u]\n", status));
                    }
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_18",
                                     "APIResizeNVRAMEx FAILED, status=[%u]\n", status));
                }
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_18",
                             "APIGetNVRAMSizeEx FAILED, status=[%u]\n", status));
        }
    }

    APIResizeNVRAMEx(AREA_RESERVED_3, SIZE_20B);
    if(OK == nvram_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_18",
                         "TESTCASE PASSED, status=[%d]\n", nvram_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_18",
                         "TESTCASE FAILED, status=[%d]\n", nvram_status));
    }

    return(nvram_status);
}



/*******************************************************************************
*
*  Function Name   : NVRAM_TestCase_19
*
*  Description     : Test to resize the area with invalid parameters
*
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives NVRAM test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS NVRAM_TestCase_19(ULONG testcase_id)
{
    STATUS          status          =   NOT_OK;
    STATUS          nvram_status    =   NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_19",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /* Resize the invalid area */
    status = APIResizeNVRAMEx(INVALID_RANGE, SIZE_40B);
    if(ILLEGAL_PARAMETER == status)
    {

        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_19",
                         "APIResizeNVRAMEx returns ILLEGAL_PARAMETER, status=[%u]\n", status));

        /* Resize AREA_RESERVED_2 to the NULL size */
        status = APIResizeNVRAMEx(AREA_RESERVED_2, NULL);
        if(ILLEGAL_PARAMETER == status)
        {

            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_19",
                             "APIResizeNVRAMEx returns ILLEGAL_PARAMETER, status=[%u]\n", status));
            nvram_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_19",
                         "APIResizeNVRAMEx(size=NULL) FAILED, status=[%u]\n", status));
        }
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_19",
                         "APIResizeNVRAMEx(invalid area_type) FAILED, status=[%u]\n", status));
    }

    if(OK == nvram_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_19",
                         "TESTCASE PASSED, status=[%d]\n", nvram_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_19",
                         "TESTCASE FAILED, status=[%d]\n", nvram_status));
    }

    return(nvram_status);
}



/*******************************************************************************
*
*  Function Name   : NVRAM_TestCase_20
*
*  Description     : Test to calculate the NVRAM area checksum with valid parameters
*
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives NVRAM test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS NVRAM_TestCase_20(ULONG testcase_id)
{
    STATUS      nvram_status    =   NOT_OK;
    STATUS      status          =   NOT_OK;
    ULONG       checksum_value  =   0;
    ULONG       checksum_value2 =   0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_20",
                     "Entry, testcase_id:[%u]\n", testcase_id));
    status = Droid_APIRequestNVRAM(AREA_RESERVED_2, SIZE_10B);
    if(OK == status)
    {
        /* Calculate the cheksum value for all area_types */
        checksum_value = APICalculateNVRAMAreaChecksumEx(AREA_RESERVED_2);
        APIResizeNVRAMEx(AREA_RESERVED_2, SIZE_20B);
        checksum_value2 = APICalculateNVRAMAreaChecksumEx(AREA_RESERVED_2);
        if((0 != checksum_value) && (0 != checksum_value2))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_20",
                             "APICalculateNVRAMAreaChecksumEx - checksum value=[%u], checksum value-After Resize=[%u]", checksum_value, checksum_value2));
            nvram_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_20",
                             "APICalculateNVRAMAreaChecksumEx - FAILED, area_type=[%u]", AREA_RESERVED_2));
        }
        APIResizeNVRAMEx(AREA_RESERVED_2, SIZE_10B);
    }

    if(OK == nvram_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_20",
                         "TESTCASE PASSED, status=[%d]\n", nvram_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_20",
                         "TESTCASE FAILED, status=[%d]\n", nvram_status));
    }

    return(nvram_status);
}



/*******************************************************************************
*
*  Function Name   : NVRAM_TestCase_21
*
*  Description     : Test to calculate the NVRAM block checksum with valid parameters
*
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives NVRAM test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS NVRAM_TestCase_21(ULONG testcase_id)
{
    STATUS      nvram_status    =   NOT_OK;
    ULONG       checksum_value  =   0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_21",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /* Calculate the NVRAM block checksum in tha area AREA_RESERVED_1 */
    checksum_value = APICalculateNVRAMBlockChecksumEx(AREA_RESERVED_1, 0, SIZE_10B);
    if(0 != checksum_value)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_21",
                         "APICalculateNVRAMBlockChecksumEx - checksum value=[%u]", checksum_value));
        nvram_status = OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_21",
                         "APICalculateNVRAMBlockChecksumEx - FAILED"));
    }

    if(OK == nvram_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_21",
                         "TESTCASE PASSED, status=[%d]\n", nvram_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_21",
                         "TESTCASE FAILED, status=[%d]\n", nvram_status));
    }

    return(nvram_status);
}



/*******************************************************************************
*
*  Function Name   : NVRAM_TestCase_22
*
*  Description     : Calculate the NVRAM area checksum with invalid area_type
*
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives NVRAM test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS NVRAM_TestCase_22(ULONG testcase_id)
{
    STATUS      nvram_status    =   NOT_OK;
    ULONG       checksum_value  =   0;
    ULONG       checksum_value1 =   0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_22",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /* Calculate the NVRAM area checksum with area_type as 0 */
    checksum_value = APICalculateNVRAMAreaChecksumEx(0);

    /* Calculate the NVRAM area checksum with invalid area_type */
    checksum_value1 = APICalculateNVRAMAreaChecksumEx(INVALID_RANGE);

    if((0 == checksum_value) && (0 == checksum_value1))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_22",
                         "APICalculateNVRAMAreaChecksumEx - checksum_value=[%u], checksum_value1=[%u]", checksum_value, checksum_value1));
        nvram_status = OK;
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_22",
                         "APICalculateNVRAMAreaChecksumEx - FAILED, checksum_value=[%u], checksum_value1=[%u]", checksum_value, checksum_value1));
    }

    if(OK == nvram_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_22",
                         "TESTCASE PASSED, status=[%d]\n", nvram_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_22",
                         "TESTCASE FAILED, status=[%d]\n", nvram_status));
    }

    return(nvram_status);
}



/*******************************************************************************
*
*  Function Name   : NVRAM_TestCase_23
*
*  Description     : Calculate the NVRAM block checksum with invalid parameters.
*
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives NVRAM test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS NVRAM_TestCase_23(ULONG testcase_id)
{
    STATUS  nvram_status        =   NOT_OK;
    STATUS  status              =   NOT_OK;
    UBYTE   *write_buffer       =   NULL;
    ULONG   checksum_value      =   0;
    UBYTE   count               =   0;
    SHORT   invalid_entry       =   -1024; /* Invalid integer */


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_23",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /* Request 20 bytes from the area AREA_RESERVED_3 */
    status = Droid_APIRequestNVRAM(AREA_RESERVED_3, SIZE_20B);
    if(OK == status)
    {
        write_buffer = (UBYTE*) APIMalloc(SIZE_20B);
        if(write_buffer != NULL)
        {
            for(count = 0; count < SIZE_10B; count++)
            {
                /* Assign the input data to the write_buffer*/
                write_buffer[count] = INPUT_DATA;
            }

            /* Calculate the checksum_value with invalid area_type */
            checksum_value = APICalculateNVRAMBlockChecksumEx(INVALID_RANGE, 0, SIZE_10B);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_23",
                             "APICalculateNVRAMBlockChecksumEx - checksum value=[%u]\n", checksum_value));
            nvram_status = ((checksum_value == 0) ? OK : NOT_OK);
            if(OK == nvram_status)
            {
                /* Calculate the checksum_value from invalid address */
                checksum_value = APICalculateNVRAMBlockChecksumEx(AREA_RESERVED_3, invalid_entry, SIZE_10B);
                if(0 != checksum_value)
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_23",
                                     "APICalculateNVRAMBlockChecksumEx [invalid addr]- checksum value=[%u], addr=[%u]\n", checksum_value, invalid_entry));
                    nvram_status = OK;
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_23",
                                     "APICalculateNVRAMBlockChecksumEx FAILED [invalid addr] - checksum value=[%u], addr=[%u]\n", checksum_value, invalid_entry));
                    nvram_status = NOT_OK;
                }

                if(OK == nvram_status)
                {
                    /* Calculate the checksum_value from invalid length */
                    checksum_value = APICalculateNVRAMBlockChecksumEx(AREA_RESERVED_3, 0, invalid_entry);
                    if(0 == checksum_value)
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_23",
                                         "APICalculateNVRAMBlockChecksumEx[invalid length] - checksum value=[%u], length=[%u]\n", checksum_value, invalid_entry));
                        nvram_status = OK;
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_23",
                                         "APICalculateNVRAMBlockChecksumEx FAILED [invalid length] - checksum value=[%u], length=[%u]\n", checksum_value, invalid_entry));
                        nvram_status = NOT_OK;
                    }
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_23",
                                     "APICalculateNVRAMBlockChecksumEx FAILED [invalid addr]\n"));
                }
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_23",
                                 "APICalculateNVRAMBlockChecksumEx FAILED [invalid area_type]\n"));
            }
            APIFree(write_buffer);
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_23",
                             "APIMalloc - write_buffer FAILED\n"));
        }
    }

    if(OK == nvram_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_23",
                         "TESTCASE PASSED, status=[%d]\n", nvram_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_23",
                         "TESTCASE FAILED, status=[%d]\n", nvram_status));
    }

    return(nvram_status);
}



/*******************************************************************************
*
*  Function Name   : NVRAM_TestCase_24
*
*  Description     : Calculate the NVRAM block checksum where address and
*                    data length exceeds the size
*
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives NVRAM test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS NVRAM_TestCase_24(ULONG testcase_id)
{
    STATUS      nvram_status    =   NOT_OK;
    ULONG       checksum_value1 =   0;
    ULONG       checksum_value2 =   0;
    ULONG       checksum_value3 =   0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_24",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    nvram_status = Droid_APIRequestNVRAM(AREA_RESERVED_3, SIZE_20B);
    if(OK == nvram_status)
    {
        /* Calculate the checksum values where address and data length exceeds the sise */
        checksum_value1 = APICalculateNVRAMBlockChecksumEx(AREA_RESERVED_3, 0, SIZE_20B+INVALID_RANGE);
        checksum_value2 = APICalculateNVRAMBlockChecksumEx(AREA_RESERVED_3,INVALID_RANGE, SIZE_20B);
        checksum_value3 = APICalculateNVRAMBlockChecksumEx(AREA_RESERVED_3, SIZE_20B, 0);
        if((0 == checksum_value1) && (0 == checksum_value2) && (0 == checksum_value3))
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_24",
                             "APICalculateNVRAMBlockChecksumEx - checksum value1=[%u], checksum value2=[%u], checksum value3=[%u],",
                             checksum_value1, checksum_value2, checksum_value3));
            nvram_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_24",
                             "APICalculateNVRAMBlockChecksumEx FAILED - checksum value1=[%u], checksum value2=[%u], checksum value3=[%u],",
                             checksum_value1, checksum_value2, checksum_value3));
        }
    }

    if(OK == nvram_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_24",
                         "TESTCASE PASSED, status=[%d]\n", nvram_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_24",
                         "TESTCASE FAILED, status=[%d]\n", nvram_status));
    }

    return(nvram_status);
}



/*******************************************************************************
*
*  Function Name   : NVRAM_TestCase_25
*
*  Description     : Test to check multiple write on same address
*
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives NVRAM test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS NVRAM_TestCase_25(ULONG testcase_id)
{
    STATUS      nvram_status            =   OK;
    STATUS      status                  =   NOT_OK;
    UBYTE       *write_buffer           =   NULL;
    UBYTE       *read_buffer            =   NULL;
    UBYTE       write_count             =   0;
    USHORT      count                   =   0;
    UBYTE       write_limit             =   3;  /* Write the data 3 times */

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_25",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /* Request 1KB from the NVRAM area AREA_RESERVED_2 */
    status = Droid_APIRequestNVRAM(AREA_RESERVED_2, SIZE_10B);
    if(OK == status)
    {
        /* Write multiple times */
        for(write_count = 0; write_count < write_limit; write_count++)
        {
            write_buffer = (UBYTE*)APIMalloc(SIZE_10B);
            if(write_buffer != NULL)
            {
                for(count = 0; count < SIZE_10B; count++)
                {
                    write_buffer[count] = INPUT_DATA + write_count;
                }

                /* write data to NVRAM area AREA_RESERVED_2 */
                status = APIWriteNVRAMEx(AREA_RESERVED_2, 0, SIZE_10B, write_buffer);
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_25",
                                 "APIWriteNVRAM returns the status=[%d]\n", status));

                APIFree(write_buffer);
                if(status != OK)
                {
                    break;
                }
            }
            else
            {
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_25",
                                 "APIMalloc (write_buffer) - FAILED\n"));
                status = NOT_OK;
                break;
            }
        }
    }

    if(OK == status)
    {
        read_buffer = (UBYTE*)APIMalloc(SIZE_10B);
        if(read_buffer != NULL)
        {
            /* Read the written data */
            status = APIReadNVRAMEx(AREA_RESERVED_2, 0, SIZE_10B, read_buffer);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_25",
                             "APIReadNVRAM returns the status=[%d]\n", status));
            if(OK == status)
            {
                for(count = 0; count < SIZE_10B; count++)
                {
                    /* Compare the read data with last written data */
                    if(write_buffer[count] != read_buffer[count])
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_25",
                                         "FAILED: Read buffer & write buffer values doesn't match"));
                        nvram_status = NOT_OK;
                        break;
                    }
                }
            }
            APIFree(read_buffer);
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_25",
                             "APIMalloc (read_buffer) - FAILED\n"));
        }
    }

    if((OK == status) && (OK == nvram_status))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_25",
                         "TESTCASE PASSED, status=[%d], read_write_nvram_status=[%u]\n", status, nvram_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_25",
                         "TESTCASE FAILED, status=[%d], read_write_nvram_status=[%u]\n", status, nvram_status));
        nvram_status = NOT_OK;
    }

    return(nvram_status);
}



/*******************************************************************************
*
*  Function Name   : NVRAM_TestCase_26
*
*  Description     : Write a file in the decremented area
*
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives NVRAM test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS NVRAM_TestCase_26(ULONG testcase_id)
{
    STATUS      status          =   NOT_OK;
    STATUS      nvram_status    =   NOT_OK;
    UBYTE       input_data      =   0;
    UBYTE       *write_buffer   =   NULL;
    ULONG       size            =   0;
    ULONG       count           =   0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_26",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /* Request 20 bytes from area AREA_RESERVED_3 */
    status = Droid_APIRequestNVRAM(AREA_RESERVED_3, SIZE_20B);
    if(OK == status)
    {
        write_buffer = (UBYTE*) APIMalloc(SIZE_20B);
        if(write_buffer != NULL)
        {
            for(count = 0; count < SIZE_20B; count++)
            {
                write_buffer[count] = input_data++;
            }

            /* Write data with all valid parameters */
            status = APIWriteNVRAMEx(AREA_RESERVED_3, 0, SIZE_20B, write_buffer);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_26",
                             "APIWriteNVRAM returns the status=[%d]\n", status));
            if(OK == status)
            {
                /* Resize the area AREA_RESERVED_3 from 20 bytes to 30 bytes */
                status = APIResizeNVRAMEx(AREA_RESERVED_3, SIZE_30B);
                if(OK == status)
                {
                    APIGetNVRAMSizeEx(AREA_RESERVED_3, &size);
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_26",
                                     "APIResizeNVRAMEx returns OK, size=[%u]\n", size));

                    /* Write data 20Byte data from the address 20 [Size of the area is 30 bytes] */
                    status = APIWriteNVRAMEx(AREA_RESERVED_3, SIZE_20B, SIZE_20B, write_buffer);
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_26",
                                     "APIWriteNVRAM returns the status=[%d]\n", status));

                    nvram_status = ((ILLEGAL_PARAMETER == status) ? OK : NOT_OK);
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_26",
                                     "APIResizeNVRAMEx FAILED , status=[%u]", status));
                }
            }
            APIFree(write_buffer);
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_26",
                             "APIMalloc [write_buffer] - FAILED\n"));
        }
    }

    APIResizeNVRAMEx(AREA_RESERVED_3, SIZE_20B);
    if(OK == nvram_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_26",
                         "TESTCASE PASSED, status=[%d]\n", nvram_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_26",
                         "TESTCASE FAILED, status=[%d]\n", nvram_status));
    }

    return(nvram_status);
}



/*******************************************************************************
*
*  Function Name   : NVRAM_TestCase_27
*
*  Description     : Read the written data after differentiate the area size
*
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives NVRAM test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS NVRAM_TestCase_27(ULONG testcase_id)
{
    STATUS      status          =   NOT_OK;
    STATUS      nvram_status    =   NOT_OK;
    UBYTE       input_data      =   0;
    UBYTE       *write_buffer   =   NULL;
    UBYTE       *read_buffer    =   NULL;
    ULONG       size            =   0;
    ULONG       count           =   0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_27",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /* Request 30 bytes to the area AREA_RESERVED_7 */
    status = Droid_APIRequestNVRAM(AREA_RESERVED_7, 20);
    if(OK == status)
    {
        write_buffer = (UBYTE*) APIMalloc(20);
        if(write_buffer != NULL)
        {
            for(count = 0; count < 20; count++)
            {
                write_buffer[count] = input_data++;
            }

            /* Write 20 bytes to the area AREA_RESERVED_7 */
            status = APIWriteNVRAMEx(AREA_RESERVED_7, 0, 20, write_buffer);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_27",
                             "APIWriteNVRAM returns the status=[%d]\n", status));

            if(OK == status)
            {
                /* Decrement the area size to 10 bytes */
                status = APIResizeNVRAMEx(AREA_RESERVED_7, 10);
                if(OK == status)
                {
                    APIGetNVRAMSizeEx(AREA_RESERVED_7, &size);
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_27",
                                     "APIResizeNVRAMEx returns OK, size=[%u]\n", size));

                    /* Again increse the area sizt to 30 bytes */
                    status = APIResizeNVRAMEx(AREA_RESERVED_7, 20);
                    if(OK == status)
                    {
                        APIGetNVRAMSizeEx(AREA_RESERVED_7, &size);
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_27",
                                         "APIResizeNVRAMEx returns OK, size=[%u]\n", size));
                        read_buffer = (UBYTE*) APIMalloc(20);
                        if(read_buffer != NULL)
                        {
                            /* Read the written data after differentiate the area size */
                            status = APIReadNVRAMEx(AREA_RESERVED_7, 0, 20, read_buffer);
                            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_27",
                                             "APIReadNVRAM returns the status=[%d]\n", status));
                            if(OK == status)
                            {
                                for(count = 0; count < 20; count++)
                                {
                                    if(write_buffer[count] != read_buffer[count])
                                    {
                                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_27",
                                                         "FAILED: Read buffer & write buffer values doesn't match\n"));
                                        nvram_status = NOT_OK;
                                        break;
                                    }
                                    else
                                    {
                                        nvram_status = OK;
                                    }
                                }
                            }
                            APIFree(read_buffer);
                        }
                        else
                        {
                            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_27",
                                             "APIMalloc (read_buffer) - FAILED\n"));
                        }
                    }
                    else
                    {
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_27",
                                         "APIResizeNVRAMEx FAILED , status=[%u]", status));
                    }
                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_27",
                                     "APIResizeNVRAMEx FAILED , status=[%u]", status));
                }

            }
            APIFree(write_buffer);
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_27",
                             "APIMalloc (write_buffer) - FAILED\n"));
        }
    }

    if(OK == nvram_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_27",
                         "TESTCASE PASSED, status=[%d]\n", nvram_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_27",
                         "TESTCASE FAILED, status=[%d]\n", nvram_status));
    }

    return(nvram_status);
}


/*******************************************************************************
*
*  Function Name   : NVRAM_TestCase_28
*
*  Description     : Request and Resize the area where the area size is greater
*                    than the NVRAM size.
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives NVRAM test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS NVRAM_TestCase_28(ULONG testcase_id)
{
    STATUS      status          =   NOT_OK;
    STATUS      nvram_status    =   NOT_OK;
    ULONG       size            =   0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_28",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /* Request AREA_RESERVED_1 where size greater than the NVRAM size */
    status = Droid_APIRequestNVRAM(AREA_RESERVED_1, SIZE_1MB);
    if(status != OK)
    {
        APIGetNVRAMSizeEx(AREA_RESERVED_1, &size);
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_28",
                         "APIRequestNVRAMEx - PASSED, Size=[%u]\n", size));

        /* Resize the area AREA_RESERVED_1 where size greater than the NVRAM size */
        status = APIResizeNVRAMEx(AREA_RESERVED_1, SIZE_1MB);
        APIGetNVRAMSizeEx(AREA_RESERVED_1, &size);
        if(status != OK)
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_28",
                              "APIResizeNVRAMEx - PASSED, Size=[%u], status=[%u]\n", size, status));
            nvram_status = OK;
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_28",
                              "APIResizeNVRAMEx returns OK [Unexpected behaviour], Size=[%u], status=[%u]\n", size, status));
            nvram_status = NOT_OK;
        }
    }

    if(OK == nvram_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_28",
                         "TESTCASE PASSED, status=[%d]\n", nvram_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_28",
                         "TESTCASE FAILED, status=[%d]\n", nvram_status));
    }

    return(nvram_status);
}



/*******************************************************************************
*
*  Function Name   : NVRAM_TestCase_29
*
*  Description     : Read the data in the STANDBY mode
*
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives NVRAM test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS NVRAM_TestCase_29(ULONG testcase_id)
{
    STATUS  status          =   NOT_OK;
    STATUS  nvram_status    =   NOT_OK;
    UBYTE   *write_buffer   =   NULL;
    UBYTE   *read_buffer    =   NULL;
    ULONG   count           =   0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_29",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /* Request AREA_RESERVED_2 with 10 bytes*/
    status = Droid_APIRequestNVRAM(AREA_RESERVED_2, SIZE_10B);
    if(OK == status)
    {
        write_buffer = (UBYTE*)APIMalloc(SIZE_10B);
        if(write_buffer != NULL)
        {
            for(count = 0; count < SIZE_10B; count++)
            {
                write_buffer[count] = INPUT_DATA;
            }

            /* Write 10 bytes data to the area AREA_RESERVED_2 */
            status = APIWriteNVRAMEx(AREA_RESERVED_2, 0, SIZE_10B, write_buffer);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_29",
                             "APIWriteNVRAM returns the status=[%d]\n", status));
            if(OK == status)
            {
                /* Set STANDBY mode*/
                status = APISetStandby(STANDBY_MODE);
                if(OK == status)
                {
                    read_buffer = (UBYTE*)APIMalloc(SIZE_10B);
                    if(read_buffer != NULL)
                    {
                        /* Read the written data in STANDBY mode */
                        status = APIReadNVRAMEx(AREA_RESERVED_2, 0, SIZE_10B, read_buffer);
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_29",
                                         "APIReadNVRAM returns the status=[%d]\n", status));

                        if(status == OK)
                        {
                            /* Again reset to NORMAL mode */
                            status = APISetStandby(NORMAL_MODE);
                            if(OK == status)
                            {
                                /* Compare tha read data with written data */
                                for(count = 0; count < SIZE_10B; count++)
                                {
                                    if(write_buffer[count] != read_buffer[count])
                                    {
                                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_29",
                                                         "FAILED: Read buffer & write buffer values doesn't match"));

                                        nvram_status = NOT_OK;
                                        break;
                                    }
                                    else
                                    {
                                        nvram_status = OK;
                                    }
                                }
                            }
                            else
                            {
                                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_29",
                                                 "APISetStandby [NORMAL_MODE]- FAILED\n"));
                            }
                        }
                        else
                        {
                            APISetStandby(NORMAL_MODE);
                        }
                        APIFree(read_buffer);
                    }
                    else
                    {
                        APISetStandby(NORMAL_MODE);
                        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_29",
                                         "APIMalloc [read_buffer]- FAILED\n"));
                    }

                }
                else
                {
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_29",
                                     "APISetStandby [STANDBY_MODE] - FAILED\n"));
                }
            }
            APIFree(write_buffer);
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_29",
                             "APIMalloc [write_buffer]- FAILED\n"));
        }
    }

    if(OK == nvram_status)
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_29",
                         "TESTCASE PASSED, status=[%d]\n", nvram_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_29",
                         "TESTCASE FAILED, status=[%d]\n", nvram_status));
    }

    return(nvram_status);
}



/*******************************************************************************
*
*  Function Name   : NVRAM_TestCase_30
*
*  Description     : Resize the area on STANDBY mode
*
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives NVRAM test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS NVRAM_TestCase_30(ULONG testcase_id)
{
    STATUS      status          =   NOT_OK;
    STATUS      nvram_status    =   NOT_OK;
    ULONG       size            =   0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "NVRAM_TestCase_30",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /* Request 10 bytes to the area AREA_RESERVED_10 */
    status = Droid_APIRequestNVRAM(AREA_RESERVED_10, SIZE_10B);
    if(OK == status)
    {
        /* Set STAND by mode */
        status = APISetStandby(STANDBY_MODE);
        if(OK == status)
        {
            APIGetNVRAMSizeEx(AREA_RESERVED_10, &size);
            nvram_status = ((size == SIZE_10B) ? OK : NOT_OK);
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_30",
                             "Droid_APIRequestNVRAM [STANDBY_MODE], Size=[%u]\n", size));

            /* Resize AREA_RESERVED_10 to 20Bytes in STANDBY mode */
            status = APIResizeNVRAMEx(AREA_RESERVED_10, SIZE_20B);

            if((OK == status) && (OK == nvram_status))
            {
                APIGetNVRAMSizeEx(AREA_RESERVED_10, &size);
                nvram_status = ((size == SIZE_20B) ? OK : NOT_OK);
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_30",
                                 "APIResizeNVRAMEx [STANDBY_MODE] - PASSED, Size=[%u]\n", size));

                /* Reset to NORMAL mode */
                status = APISetStandby(NORMAL_MODE);
                if((OK == status) && (OK == nvram_status))
                {
                    /* Check the resized size */
                    APIGetNVRAMSizeEx(AREA_RESERVED_10, &size);
                    nvram_status = ((size == SIZE_20B) ? OK : NOT_OK);
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_30",
                                     "APIResizeNVRAMEx[NORMAL_MODE], Size=[%u]\n", size));
                }
                else
                {
                    nvram_status = NOT_OK;
                    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_30",
                                     "APISetStandby [NORMAL_MODE] - FAILED, status=[%u], nvram_status=[%u]\n", status, nvram_status));
                }
            }
            else
            {
                APISetStandby(NORMAL_MODE);
                nvram_status = NOT_OK;
                DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_30",
                                 "APIResizeNVRAMEx - FAILED, status=[%u], nvram_status=[%u]\n", status, nvram_status));
            }
        }
        else
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "NVRAM_TestCase_30",
                             "APISetStandby [STANDBY_MODE] - FAILED, status=[%u], nvram_status=[%u]\n", status, nvram_status));
        }
        APIResizeNVRAMEx(AREA_RESERVED_10, SIZE_10B);
    }

    if((OK == status) && (OK == nvram_status))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_30",
                         "TESTCASE PASSED, status=[%u], nvram_status=[%u]\n", status, nvram_status));
    }
    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE, "NVRAM_TestCase_30",
                         "TESTCASE FAILED, status=[%u], nvram_status=[%u]\n", status, nvram_status));
        nvram_status = NOT_OK;
    }

    return(nvram_status);
}
