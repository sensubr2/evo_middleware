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
#ifdef ZLIB_MULTI_FS_SUPPORT
#include "zlib_fs_port.h"
#endif

/* Local defines */
#define Z_OK           ( 0 )
#define Z_DATA_ERROR   ( -3 )

/* undef macros before assigning values based on the defined FD */
#undef F_OPEN_R
#undef F_OPEN_W
#undef F_CLOSE

#if defined(TEMPFS_USED)
#define F_OPEN_R(X)       fopen(X, "r");
#define F_OPEN_W(X)      fopen(X, "w");
#define F_CLOSE             fclose
#else
#define F_OPEN_R(X)       BFS_API_Open(X,READONLY);
#define F_OPEN_W(X)      BFS_API_Open(X,WRITEONLY);
#define F_CLOSE             BFS_API_Close
#endif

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
#if defined(TEMPFS_USED)
    FILE *input_file_handle = NULL;
    FILE *output_file_handle = NULL;
#else	
    BFS_FILE *input_file_handle = NULL;
    BFS_FILE *output_file_handle = NULL;
#endif
    int zlib_ret_val = Z_DATA_ERROR;
#ifdef ZLIB_MULTI_FS_SUPPORT
    ZLIB_PORT_FILE_INFO zlib_input_fp_info = {0};
    ZLIB_PORT_FILE_INFO zlib_output_fp_info = {0};
#if defined(ENABLE_BFS_USED)
    ZLIB_FILE_SCHEME file_schema_type = ZLIB_BFS_FILE_SCHEME;
#else 
    ZLIB_FILE_SCHEME file_schema_type = ZLIB_TEMPFS_FILE_SCHEME;
#endif
#endif

    /*  WARNING...!!!
     *    
     * 1. Before calling this function, the source & destination file must be closed.
     *
     **/

    if ( ( input_file != NULL ) &&
         ( output_file != NULL ) )
    {
        input_file_handle = F_OPEN_R((char*)input_file);

        if ( input_file_handle != NULL )
        {
            output_file_handle = F_OPEN_W((char*)output_file);

            if ( output_file_handle != NULL )
            {
#ifdef ZLIB_MULTI_FS_SUPPORT
                zlib_input_fp_info.fp = input_file_handle;
                zlib_input_fp_info.scheme= file_schema_type;

                zlib_output_fp_info.fp = output_file_handle;
                zlib_output_fp_info.scheme= file_schema_type;

                zlib_ret_val = ZLibUncompressFile( (void*)&zlib_input_fp_info, (void*)&zlib_output_fp_info );
#else
                zlib_ret_val = ZLibUncompressFile( input_file_handle, output_file_handle );
#endif
                if ( zlib_ret_val == Z_OK )
                {
                    status = ZLIB_STATUS_OK;
                }
                else
                {
                    status =  ZLIB_STATUS_NOT_OK ;
                }
                
                F_CLOSE( output_file_handle );
            }
            else
            {
                status =  ZLIB_STATUS_NOT_OK ;
            }
            
            F_CLOSE( input_file_handle );
        }        
    }

    return ( status );
}

