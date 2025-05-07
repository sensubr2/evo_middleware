/*****************************************************************************
*  Copyright (c) 1996 - 2006  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : TV Portal
*  Task/Module Name    : GFX
*  File Name           : jdinternals.h
*  Author              : Balaguru R
*  Originated          :
*  Description         : This file contains Helper functions used for decoding
******************************************************************************/
#ifndef _JDINTERNALS_H
#define _JDINTERNALS_H

#ifdef JPEGDECODE_USED

/* Macro definitions */
#define JPEG_AVAILABLE_INTERNAL_MEMORY 0x100000 /* 1 MB */

#define CHECK_AVAILABLE_MEMORY(size)\
    if((((j_decompress_ptr)cinfo)->total_memory_used + size) > JPEG_AVAILABLE_INTERNAL_MEMORY) { \
CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"jdinternals header","Total Memory Requested by JPEG Decoder:%uKB",(((j_decompress_ptr)cinfo)->total_memory_used + size)/1024));\
        ERREXIT((j_decompress_ptr)cinfo,JERR_OUT_OF_MEMORY);\
    }

#define UPDATE_MEMORY_CONSUMED(size)\
    ((j_decompress_ptr)cinfo)->total_memory_used += size

/* Internal Function declarations */
/* Create/delete the main structures created by JPEG decoder */
void CreateJPEGDecoder(j_decompress_ptr cinfo);
void DeleteJPEGDecoder(j_decompress_ptr cinfo);

/* Helper function for Header parsing */
STATUS Extract_Image_Size(
                           BUFFER *in_buffer,
                           USHORT *image_height,
                           USHORT *image_width
                         );

/* Error handlers */
void my_error_exit (j_common_ptr cinfo);
STATUS errcode_conversion_from_jpeg_to_application(LONG msg_code);

/* Functions associated with Transparency */
void InitColorPaletteEntries(void);
void SetColorPaletteTransparentEntries(LONG i32Loop);
STATUS IsEntryInColorPaletteTransparent(LONG palette_index);
STATUS CheckColorPaletteFullyTransparent(void);

void ConvertJPEGRow24bitTo16bit(
                               struct jpeg_decompress_struct const *cinfo,
                               void const * input_line_buffer,
                               void *output_line_buffer, 
                               void *temp_line_buffer
                               );
#endif
#endif

