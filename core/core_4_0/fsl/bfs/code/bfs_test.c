/*****************************************************************************
*  Copyright (c) 2008  : NDS
*
*  P R O P R I E T A R Y	&	 C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV Core
*  Task/Module Name    : CDB
*  File Name           : bfs.c
*  Author              : Akash R
*  Creation Date       : 03/July/2009.
*
*  Description         : The file contains the test routines to be used just to 
*                        test the functionality of BFS. It should not be enabled
*                        without enabling actual BFS feature.
*
******************************************************************************/

/* ANSI Standard Includes */
#include "stdio.h"
#include "string.h"

/* General Includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* API Includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"
#include "bfs.h"

/*
 * This file can be compiled by typing "BFS_TEST_ROUTINE=used" along with the 
 * project specific command during compilation.
 */

#ifndef BFS_INFO_DUMP
#error "Cant run the test routine without info dump. Enable BFS_INFO_DUMP"
#endif

#ifndef CORE_BFS_DBG
#error "Cant run the test routine without debugs. Enable CORE_BFS_DBG"
#endif

#ifndef BFS_USED
#error "Cant run the test routine without the BFS feature."
#endif


#define NUM_TEST_FILES  ( 10 ) /* change this as required. */

typedef struct _test_bfs_file_
{
	char                     fname[BFS_MAX_FILE_NAME_LEN];
	UINT                     size;
    ULONG                    created_time;
	ULONG                    offset;
	BFS_FILE_MODE_SUPPORTED  mode;
	FILE_SECTOR*             sectorTable[MAX_SECTORS_PER_FILE];
	BFS_FILE_MODE_SUPPORTED  test_mode;    
    BFS_FILE*                handler; 
}TEST_BFS_FILE;

static TEST_BFS_FILE bfs_test_array[ NUM_TEST_FILES ];

/*******************************************************************************
*
*    Function Name : GenerateFileMode
*    Description   : 
*
*    Parameters    : 
*    Changes       : 
*    Returns       : 
*
******************************************************************************/
void GenerateFileMode ( USHORT index, BFS_FILE_MODE_SUPPORTED *mode )
{
    if ( index < ( NUM_TEST_FILES / 4 ) )
    {
        *mode = READONLY;
    }
    else if ( index < ( NUM_TEST_FILES / 2 ) )
    {
        *mode = WRITEONLY;
    }
    else if ( index < ( 3 * NUM_TEST_FILES / 4 ) )
    {
        *mode = READWRITE_WRITE_FROM_EOF;
    }
    else
    {
        *mode = READWRITE_WRITE_FROM_BEGINNING;
    }
}

/*******************************************************************************
*
*    Function Name : GenerateFileName
*    Description   : 
*
*    Parameters    : 
*    Changes       : 
*    Returns       : 
*
******************************************************************************/
void GenerateFileName( UBYTE* return_file_name )
{
    UBYTE loc_file_name[20] = "file_";
    UBYTE ext[4] = ".db";
    static USHORT number = 0;

    sprintf( loc_file_name, "%s%d%s", loc_file_name, number, ext );
    number++;

    memcpy ( return_file_name, loc_file_name, strlen ( loc_file_name ) );
}

/*******************************************************************************
*
*    Function Name : GenerateFileName_Rename
*    Description   : 
*
*    Parameters    : 
*    Changes       : 
*    Returns       : 
*
******************************************************************************/
void GenerateFileName_Rename( UBYTE* return_file_name )
{
    UBYTE loc_file_name[30] = "file_rename_";
    UBYTE ext[4] = ".db";
    static USHORT number = 0;

    sprintf( loc_file_name, "%s%d%s", loc_file_name, number, ext );
    number++;

    memcpy ( return_file_name, loc_file_name, strlen ( loc_file_name ) );
}

/*******************************************************************************
*
*    Function Name : InitialiseTestArray
*    Description   : 
*
*    Parameters    : 
*    Changes       : 
*    Returns       : 
*
******************************************************************************/
void InitialiseTestArray()
{
	USHORT index;
	for ( index = 0; index < NUM_TEST_FILES; index++ )
	{
		bfs_test_array[index].fname[0] = '\0';
        bfs_test_array[index].test_mode = 0;
        bfs_test_array[index].handler = NULL;
	}
}

/*******************************************************************************
*
*    Function Name : BFS_TEST_OpenFiles
*    Description   : 
*
*    Parameters    : 
*    Changes       : 
*    Returns       : 
*
******************************************************************************/
void BFS_TEST_OpenFiles( USHORT num_files_to_test )
{
    USHORT index;	

    for ( index = 0; index < num_files_to_test; index++ )
    {
        GenerateFileName(bfs_test_array[index].fname);
        GenerateFileMode(index, &(bfs_test_array[index].test_mode) );	
        
        bfs_test_array[index].handler = BFS_API_Open( bfs_test_array[index].fname, 
                                              bfs_test_array[index].test_mode);       
    }
}

/*******************************************************************************
*
*    Function Name : BFS_TEST_WriteFiles
*    Description   : 
*
*    Parameters    : 
*    Changes       : 
*    Returns       : 
*
******************************************************************************/
void BFS_TEST_WriteFiles ( USHORT num_files_to_test, USHORT num_of_times, 
                           BOOLEAN test_seek )
{
    USHORT index;
    USHORT i = 0;
    int ret_value = 0;	
    UBYTE test_str[51] = "This is a test string. This is junk data! Thanks! ";
    /* The aboves string is the data that will be written into all the files.
     * This is just for test purpose. */

    for ( index = 0; index < num_files_to_test; index++ )
    {		
		ret_value = 0;
        for ( i = 0; i < num_of_times; i++ )
        {
            ret_value += BFS_API_Write( test_str, strlen ( test_str ), 
                                    bfs_test_array[index].handler);
            if ( test_seek == TRUE)
            {
                BFS_API_Seek( bfs_test_array[index].handler, 750, SEEK_FROM_CURR_OFFSET );
            }
        }

		BFS_API_Close(bfs_test_array[index].handler);
    }
}

/*******************************************************************************
*
*    Function Name : BFS_TEST_DeleteAll
*    Description   : 
*
*    Parameters    : 
*    Changes       : 
*    Returns       : 
*
******************************************************************************/
void BFS_TEST_DeleteAll()
{
	USHORT index = 0;
	for ( index = 0; index < NUM_TEST_FILES; index++ )
    {
        BFS_API_Delete(bfs_test_array[index].fname);
    }
}

/*******************************************************************************
*
*    Function Name : BFS_TEST_Rename
*    Description   : 
*
*    Parameters    : 
*    Changes       : 
*    Returns       : 
*
******************************************************************************/
void BFS_TEST_Rename( USHORT num_files_to_test)
{
	USHORT index;
	UBYTE test[50] = "";

	for ( index = 0; index < num_files_to_test; index++ )
	{
	    GenerateFileName_Rename (test);
            if ( BFS_API_Rename(bfs_test_array[index].fname, test ) == OK )
	    {
                strcpy(bfs_test_array[index].fname, test );
	    }
	}
}

/*******************************************************************************
*
*    Function Name : BFS_TEST_ReadFiles
*    Description   : 
*
*    Parameters    : 
*    Changes       : 
*    Returns       : 
*
******************************************************************************/
void BFS_TEST_ReadFiles( USHORT num_files_to_test)
{
	UBYTE test_array[200] = "";
	USHORT ret_value, i, index;	
	USHORT temp_index = 0;

	for ( index = 0; index < num_files_to_test; index++ )
    {
        bfs_test_array[index].handler = NULL;
		bfs_test_array[index].handler = BFS_API_Open(bfs_test_array[index].fname, READONLY);

		if ( bfs_test_array[index].handler  != NULL )
		{
    		ret_value = 0;   				
    			
    		ret_value = BFS_API_Read( test_array, 200, bfs_test_array[index].handler);
    
#if 0 /* Enable this if you want to print the data in each file. */
    		printf("data:");
    		for (temp_index = 0; temp_index< ret_value; temp_index++) 
    		{
    			printf("%c", test_array[temp_index]);
    		}
    
    		printf("\n\n");
#endif
    		BFS_API_Close(bfs_test_array[index].handler);
		}
    }
}

/*******************************************************************************
*
*    Function Name : BFS_TEST_Function
*    Description   : 
*
*    Parameters    : 
*    Changes       : 
*    Returns       : 
*
******************************************************************************/
void BFS_TEST_Function(void)
{

    InitialiseTestArray();

    BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,  "BFS_TEST_Function", 
              "Memory left in BFS:%d", BFS_API_GetFreeSpaceLeft() ));
    
    BFS_TEST_OpenFiles( NUM_TEST_FILES );

    print_all_files_details();
   
    BFS_TEST_WriteFiles ( NUM_TEST_FILES, 50, TRUE );

    BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,  "BFS_TEST_Function", 
          "Memory left in BFS:%d", BFS_API_GetFreeSpaceLeft() ));
   
    print_all_files_details();
   
    BFS_TEST_Rename(NUM_TEST_FILES);
   
    print_all_files_details();
   
    BFS_TEST_ReadFiles(NUM_TEST_FILES);
   
    print_all_files_details();
    
    BFS_TEST_DeleteAll();

    BFS_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,  "BFS_TEST_Function", 
          "Memory left in BFS:%d", BFS_API_GetFreeSpaceLeft() ));
   
   	print_all_files_details();
}

