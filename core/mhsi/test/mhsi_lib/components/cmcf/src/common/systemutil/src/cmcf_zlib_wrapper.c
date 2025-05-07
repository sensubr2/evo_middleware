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
* Task/Module Name :
* File Name        :
* Author           :
* Originated       :
*
* Description      : Interface to uncompress any file using z-lib technique.
*
******************************************************************************/
/* Intermodule includes */
#include "types.h"
#include "system_common.h"
#include "zlib_util.h"
#include "apitype.h"
/* Local defines */
#define Z_OK           ( 0 )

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
    int zlib_ret_val = ZLIB_STATUS_NOT_OK;

    if ( ( input_file != NULL ) &&
         ( output_file != NULL ) )
    {
        zlib_ret_val = ZLibUncompressFile( input_file, output_file );

        if ( zlib_ret_val == Z_OK )
        {
            status = ZLIB_STATUS_OK;
        }
        else
        {
            status =  ZLIB_STATUS_NOT_OK ;
        }
    }

    return ( status );
}
