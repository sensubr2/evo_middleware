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
* File Name        : cmcf_xz_util.c
* Author           : Deepa Mathew
* Originated       :
*
* Description : Interface to uncompress any file using xz method.
*
******************************************************************************/
/* General includes */
#include "type.h"

/* Intermodule includes */
#include "system_common.h"
#include "ucos.h"
#include "xz.h"
#include "xz_util.h"

#if !defined(CMCF_XZ_IN_BUFF_SIZE)
#define CMCF_XZ_IN_BUFF_SIZE (4 * 1024 * 1024)
#endif

 

#if !defined(CMCF_XZ_OUT_BUFF_SIZE)
#define CMCF_XZ_OUT_BUFF_SIZE (8 * 1024 * 1024)
#endif


static uint8_t xz_in[CMCF_XZ_IN_BUFF_SIZE];
static uint8_t xz_out[CMCF_XZ_OUT_BUFF_SIZE];


SYSTEM_STATUS  XZ_API_UncompressFile(uint8_t* source, uint8_t * dest)
{
    SYSTEM_STATUS status = XZ_STATUS_ERROR;
  struct xz_buf iobuf;
  struct xz_dec *dec;
  enum xz_ret r;
  FILE *input_file_handle = NULL;
  FILE *output_file_handle = NULL;

  input_file_handle = fopen((const char *)source, "rb");

  if ( input_file_handle != NULL )
  {
    output_file_handle = fopen((const char *)dest, "w+");
    if ( output_file_handle != NULL )
    {
        fread(xz_in, CMCF_XZ_IN_BUFF_SIZE, 1, input_file_handle);

        iobuf.in = xz_in;
        iobuf.in_pos = 0;
        iobuf.in_size = sizeof(xz_in);
        iobuf.out = xz_out;
        iobuf.out_pos = 0;  // out_pos contains the resulting decompressed size after xz_dec_run() returns
        iobuf.out_size = CMCF_XZ_OUT_BUFF_SIZE;

        // init CRC lookup table
        xz_crc32_init();

        // allocate/initialize decoder
        dec = xz_dec_init(XZ_SINGLE, 0);
        if(dec != NULL) {
            // run decoder
            r = xz_dec_run(dec, &iobuf);

            if ((iobuf.out_pos) && (r == XZ_STREAM_END))
            {
                fwrite(iobuf.out, 1, iobuf.out_pos, output_file_handle);
                status = XZ_STATUS_OK;
            }
            // deinitialize/deallocate decoder
            xz_dec_end(dec);
        }

        fclose(output_file_handle);
    }
    fclose(input_file_handle);
  }
  return status;
}

