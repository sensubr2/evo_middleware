/*****************************************************************************
* Copyright (c) NDS Limited 2005
*
* P R O P R I E T A R Y  & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
* Project Name     : MH Core
* Task/Module Name : Common Middleware Components Framework.
* File Name        : cmcf_zlib_util.c
* Author           : Akash R
* Originated       :
*
* Description      : Interface to uncompress any file using z-lib technique.
*
******************************************************************************/
/* General includes */
#include "type.h"

/* Intermodule includes */
#include "system_common.h"
#include "zlib_util.h"
#include "ucos.h"
#include "bfs.h"

/* Local defines */
#define Z_OK           ( 0 )
#define Z_DATA_ERROR   ( -3 )

/*******************************************************************************
 *
 *  Function Name 		      : ZLIB_API_UncompressFile
 *  Description   		      : This interface uncompresses the input file.
 *                
 *  param[in]  input_file       : absolute path of the input file
 *  param[in]  output_file     : absolute path of the output file
 *
 *  Returns       			: #ZLIB_STATUS_OK on successful de-compression.
 *          		                      #ZLIB_STATUS_ERROR on failure.
 *
 *
 ******************************************************************************/
SYSTEM_STATUS ZLIB_API_UncompressFile(
                     uint8_t  *input_file,
                     uint8_t  *output_file)
{
    SYSTEM_STATUS status = ZLIB_STATUS_ERROR;
    BFS_FILE *input_file_handle = NULL;
    BFS_FILE *output_file_handle = NULL;
    int zlib_ret_val = Z_DATA_ERROR;

    /*  WARNING...!!!
     *    
     * 1. Currently for evolution stack, this function supports BFS calls ONLY. 
     * 2. Before calling this function, the source & destination file must be closed.
     *
     **/

    if ( ( input_file != NULL ) &&
         ( output_file != NULL ) )
    {
        input_file_handle = BFS_API_Open((char*)input_file, READONLY);

        if ( input_file_handle != NULL )
        {
            output_file_handle = BFS_API_Open((char*)output_file, WRITEONLY);

            if ( output_file_handle != NULL )
            {
                zlib_ret_val = ZLibUncompressFile( input_file_handle, output_file_handle );

                if ( zlib_ret_val == Z_OK )
                {
                    status = ZLIB_STATUS_OK;
                }
                else
                {
                    status =  ZLIB_STATUS_NOT_OK ;
                }
                
                (void)BFS_API_Close( output_file_handle );
            }
            else
            {
                status =  ZLIB_STATUS_NOT_OK ;
            }
            
            (void)BFS_API_Close( input_file_handle );
        }        
    }

    return ( status );
}

