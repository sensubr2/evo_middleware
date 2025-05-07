/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

FILE:          zlib_test.c

DESCRIPTION:   Colection CUnit tests for the Zlib module

#include <string.h>
/* General includes */
#include "type.h"
#include <stdint.h>
#include "stdbool.h"
#include "stdio.h"

#include "coredbg.h"


#include "system_common.h"
#include "zlib_util.h"
#include "bfs.h"
#ifdef CUNIT_USE_BASIC
#include "Basic.h"
#else   /* CUNIT_USE_BASIC */
#include "Automated.h"
#endif  /* CUNIT_USE_BASIC */
#include <CUnit.h>


int termzlibSuite(void)
{
    return ( 0 );
}

int initzlibSuite(void)
{
    return ( 0 );
}

void testNullInputFile()
{
    if ( ZLIB_API_UncompressFile(NULL,"abc.db") != SYSTEM_STATUS_INVALID_PARAMETER )
    {        
        CU_ASSERT(0);
    }
}

void testNullOutputFile()
{
    if ( ZLIB_API_UncompressFile("abc.db", NULL ) != SYSTEM_STATUS_INVALID_PARAMETER )
    {        
        CU_ASSERT(0);
    }
}


void testInvalidInputFile( void ) 
{
    if ( ZLIB_API_UncompressFile("abc.dbc", "abc.db" ) != SYSTEM_STATUS_INVALID_PARAMETER )
    {
        CU_ASSERT(0);
    }
}

void testMultipleReads( void )
{
    BFS_API_Open("abc.dbc", WRITEONLY );
    
    if ( ZLIB_API_UncompressFile("abc.dbc", "abc.db" ) != SYSTEM_STATUS_INVALID_PARAMETER )
    {
        CU_ASSERT(0);
    }
    
}

#define WRITE_BUF_SIZE ( 100 )

void testcorruptedInputFile( void )
{
    BFS_FILE* fh = NULL;
    int bytes_written = 0;
    char ar_buffer[WRITE_BUF_SIZE];
    SYSTEM_STATUS error;
    char input_file[10] = "abcd.dbc";
    char output_file[10] = "abcd.db";

    
    fh = BFS_API_Open(&input_file[0], WRITEONLY );

    memset(ar_buffer, 0x00, WRITE_BUF_SIZE );

    bytes_written = BFS_API_Write(&ar_buffer[0], WRITE_BUF_SIZE, fh);

    BFS_API_Close(fh);
    
    if ( ( error = ZLIB_API_UncompressFile(&input_file[0], &output_file[0] ) ) != SYSTEM_STATUS_NOT_OK )
    {
        CU_ASSERT(error);
    }
}

/* this is the byte array for a compressed file. */
UBYTE ar_buffer[500] = { 
0x78, 0x9C, 0x7D, 0x90, 0x5D, 0x6B, 0x83, 0x30,
0x14, 0x86, 0xEF, 0x0B, 0xFD, 0x15, 0xC3, 0xDE,
0x69, 0xEA, 0x57, 0x95, 0x81, 0x14, 0xB7, 0x56,
0xB6, 0xD1, 0xC1, 0x60, 0x5F, 0xEC, 0x6A, 0x1C,
0xF5, 0xA8, 0xC1, 0x68, 0x82, 0x89, 0xCD, 0xFC,
0xF7, 0x4B, 0xDD, 0x58, 0xD9, 0x2E, 0x06, 0x21,
0x90, 0xF7, 0x24, 0xCF, 0x39, 0x79, 0x1A, 0xA5,
0xC4, 0x25, 0x21, 0x5A, 0x6B, 0x67, 0xE2, 0xA3,
0x1A, 0x73, 0x74, 0x0A, 0xDE, 0x11, 0x0D, 0xAA,
0x68, 0xB6, 0xC7, 0xC4, 0x4B, 0x53, 0x58, 0xD7,
0x65, 0x74, 0xCD, 0xEE, 0x97, 0x8B, 0xE6, 0xFF,
0xBB, 0x9B, 0xE7, 0x8F, 0xE9, 0xEA, 0xE5, 0x2D,
0xB8, 0x1B, 0xF7, 0xAB, 0x0A, 0x41, 0x8D, 0x03,
0x26, 0x82, 0xC1, 0x84, 0xC3, 0x3B, 0x76, 0x39,
0x96, 0x25, 0x96, 0x3F, 0x0C, 0x45, 0x3B, 0x94,
0xBC, 0xA2, 0x7D, 0x49, 0xC1, 0x99, 0xF7, 0x39,
0x99, 0x79, 0x07, 0x5A, 0x21, 0x79, 0x14, 0x74,
0xA0, 0x6A, 0x04, 0x46, 0xD5, 0x64, 0x0E, 0x08,
0x2D, 0xED, 0x6B, 0xFB, 0x69, 0x40, 0x24, 0xAF,
0x0D, 0xF6, 0xB6, 0x19, 0xC0, 0xD6, 0xC0, 0x5A,
0x1B, 0x18, 0xEF, 0x91, 0xC0, 0xA0, 0x68, 0xC1,
0x50, 0x36, 0x5C, 0x93, 0xCD, 0xDA, 0x8B, 0x42,
0x2F, 0x74, 0x8A, 0x4E, 0x9E, 0xFB, 0xF1, 0x0E,
0xA6, 0x96, 0x7F, 0xCD, 0x6B, 0xC0, 0x06, 0x26,
0xC9, 0x80, 0x52, 0xD9, 0x8A, 0xDB, 0xDD, 0x64,
0x6B, 0xD3, 0xF3, 0xD7, 0x07, 0x2B, 0x28, 0x30,
0xE7, 0xBC, 0x9D, 0x5F, 0x30, 0x47, 0x34, 0x62,
0x3B, 0x26, 0xA7, 0xBA, 0xE5, 0xA7, 0x96, 0x97,
0x99, 0xB5, 0x5C, 0xFC, 0x11, 0x61, 0xB2, 0x59,
0x85, 0xE5, 0x67, 0x47, 0xCB, 0xDF, 0xF9, 0x9B,
0x9D, 0x70, 0x0F, 0x71, 0x56, 0x37, 0x81, 0xE5,
0x6D, 0xBE, 0x85, 0x98, 0x7C, 0x40, 0x06, 0x0A,
0xCB, 0x55, 0x93, 0x78, 0x11, 0xC2, 0x59, 0x89,
0xA0, 0x05, 0x48, 0xD0, 0x98, 0x3B, 0x35, 0xE7,
0x35, 0x3B, 0x21, 0x8D, 0x19, 0x52, 0xB4, 0x63,
0x07, 0x43, 0x5F, 0x93, 0x1B, 0xE8, 0x84, 0x82,
0x07, 0x90, 0x32, 0xCD, 0xD2, 0xDB, 0xC3, 0x7E,
0x97, 0x2A, 0x85, 0x26, 0xBA, 0x08, 0x83, 0xD8,
0xF7, 0xE3, 0x28, 0x0E, 0xC3, 0xB5, 0x1B, 0xC4,
0x51, 0xE0, 0xBA, 0xC1, 0x27, 0x76, 0xF3, 0xA2,
0x04 };

UBYTE read_back_buffer[2000];

void testSuccessfulUncompression( void )
{
    BFS_FILE* fh = NULL;
    int bytes_written = 0;
    int size_to_write = 321;
    SYSTEM_STATUS error; 

    fh = BFS_API_Open("test.dbc", WRITEONLY );    

    if ( fh != NULL )
    {
        BFS_API_Write(&ar_buffer[0], size_to_write, fh);    
        BFS_API_Close(fh);    
    }
    
    if ( ( error = ZLIB_API_UncompressFile("test.dbc", "abc.db" ) ) != SYSTEM_STATUS_OK )
    {
        CU_ASSERT(error);
    }
    else
    {
        fh = BFS_API_Open("abc.db", READONLY);

        if ( fh != NULL )
        {
            int uncomp_file_size = 0, i;           
           
            BFS_API_GetFileSize(fh, &uncomp_file_size);

            BFS_API_Read(read_back_buffer, uncomp_file_size, fh );


            for ( i = 0; i < uncomp_file_size; i++)
            {
                printf("0x%02X, ", read_back_buffer[i] );

                if ( ( ( i + 1 ) % 8 ) == 0 )
    			{
    				printf("\n");
    			}
            }    /* These logs can be collected & converted to a file externally & viewed.*/

            BFS_API_Close(fh);
        }
    }
}

CU_ErrorCode addZlibTests(CU_pSuite pSuite)
{
    CU_pTest pT_Run = NULL;

    pT_Run = CU_add_test(pSuite, "1.1 NULL input file", testNullInputFile);
    if(pT_Run == NULL)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    pT_Run = CU_add_test(pSuite, "1.2 NULL output file", testNullOutputFile);
    if(pT_Run == NULL)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    pT_Run = CU_add_test(pSuite, "1.3 Invalid Input File", testInvalidInputFile);
    if(pT_Run == NULL)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    pT_Run = CU_add_test(pSuite, "1.4 Read already open file", testMultipleReads);
    if(pT_Run == NULL)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    pT_Run = CU_add_test(pSuite, "1.5 corrupted input file", testcorruptedInputFile);
    if(pT_Run == NULL)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    pT_Run = CU_add_test(pSuite, "1.6 Successful Uncompression", testSuccessfulUncompression);
    if(pT_Run == NULL)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }
}

void zlib_test_main()
{
    CU_pSuite pSuite = NULL;
    CU_ErrorCode error = CUE_SUCCESS;

    if (CUE_SUCCESS != CU_initialize_registry() )
    {
        error = CU_get_error();
    }

    pSuite = CU_add_suite("ZLib Suite", initzlibSuite, termzlibSuite);
    
    if (NULL == pSuite)
    {        
        error = CU_get_error();
        CU_cleanup_registry();
    }

    if ( CUE_SUCCESS != addZlibTests(pSuite))
    {
        error = CU_get_error();
    }
    
#ifdef CUNIT_USE_BASIC
    CU_basic_run_tests();
    error = CU_get_error();
#else /* CUNIT_USE_BASIC */
    CU_set_output_filename("/NDS/zlib");
    CU_automated_run_tests();
    error = CU_list_tests_to_file();
#endif /* CUNIT_USE_BASIC */

    CU_cleanup_registry();
    return (int32_t)error;
}
